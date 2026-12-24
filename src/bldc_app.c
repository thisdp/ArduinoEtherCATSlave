/*
 * bldc_app.c - CiA402 drive state machine and mode dispatch.
 *
 * Called cyclically from APPL_Application() (SSC-Device.c) which itself runs
 * from MainLoop(). All objects live in SSC-DeviceObjects.h and are accessed
 * through their extern declarations, so this file must stay C.
 */
#include "ssc/ecat_def.h"
#include "ssc/SSC-Device.h"
#include "bldc_app.h"

/* -------------------------------------------------------------------------
 *  internal state
 * ---------------------------------------------------------------------- */
typedef enum {
   CIA_NOT_READY = 0,
   CIA_SWITCH_ON_DISABLED,
   CIA_READY_TO_SWITCH_ON,
   CIA_SWITCHED_ON,
   CIA_OPERATION_ENABLED,
   CIA_QUICK_STOP,
   CIA_FAULT_REACTION,
   CIA_FAULT
} CIA_STATE;

static CIA_STATE s_state = CIA_SWITCH_ON_DISABLED;
static UINT16    s_prevControl = 0;

/* exported for the sketch status line */
volatile UINT16  gCiaState = CIA_SWITCH_ON_DISABLED;
volatile UINT16  gCiaMode  = 0;

/* mode values (CiA402) */
#define MODE_PP   1
#define MODE_PV   3
#define MODE_PT   4
#define MODE_CSP  8
#define MODE_CSV  9
#define MODE_CST  10

/* -------------------------------------------------------------------------
 *  statusword encoding
 * ---------------------------------------------------------------------- */
static UINT16 buildStatusword(void)
{
   UINT16 sw = 0;

   switch (s_state) {
   case CIA_NOT_READY:
      break;                                  /* xxxx xxxx x0xx 0000 */
   case CIA_SWITCH_ON_DISABLED:
      sw = 0x0040;                            /* xxxx xxxx x1xx 0000 */
      break;
   case CIA_READY_TO_SWITCH_ON:
      sw = 0x0021;                            /* xxxx xxxx x01x 0001 */
      break;
   case CIA_SWITCHED_ON:
      sw = 0x0023;                            /* xxxx xxxx x01x 0011 */
      break;
   case CIA_OPERATION_ENABLED:
      sw = 0x0027;                            /* xxxx xxxx x01x 0111 */
      break;
   case CIA_QUICK_STOP:
      sw = 0x0007;                            /* xxxx xxxx x00x 0111 */
      break;
   case CIA_FAULT_REACTION:
      sw = 0x000F;                            /* xxxx xxxx x0xx 1111 */
      break;
   case CIA_FAULT:
      sw = 0x0008;                            /* xxxx xxxx x0xx 1000 */
      break;
   }

   /* voltage enabled once the drive is powered */
   sw |= 0x0010;
   /* remote: controlword is taken from the bus */
   sw |= 0x0200;
   return sw;
}

/* -------------------------------------------------------------------------
 *  state machine
 * ---------------------------------------------------------------------- */
static void runStateMachine(UINT16 cw)
{
   BOOL faultReset = ((cw & 0x0080) != 0) && ((s_prevControl & 0x0080) == 0);
   /* CiA402 commands are decoded as exact bit patterns, not bit masks:
    *   0x00 disable voltage  0x02 quick stop  0x06 shutdown
    *   0x07 switch on        0x0F enable operation            */
   UINT16 cmd = cw & 0x000F;

   switch (s_state) {
   case CIA_NOT_READY:
      /* the drive cannot leave this state on its own; a fault reset is the
       * only way out (same handling as the fault state below) */
      if (faultReset) s_state = CIA_SWITCH_ON_DISABLED;
      break;
   case CIA_SWITCH_ON_DISABLED:
      if (faultReset) s_state = CIA_SWITCH_ON_DISABLED;
      if (cmd == 0x0006) s_state = CIA_READY_TO_SWITCH_ON;
      break;

   case CIA_READY_TO_SWITCH_ON:
      if (cmd == 0x0007) s_state = CIA_SWITCHED_ON;
      else if (cmd == 0x0000) s_state = CIA_SWITCH_ON_DISABLED;
      break;

   case CIA_SWITCHED_ON:
      if (cmd == 0x000F) s_state = CIA_OPERATION_ENABLED;
      else if (cmd == 0x0006) s_state = CIA_READY_TO_SWITCH_ON;
      else if (cmd == 0x0000) s_state = CIA_SWITCH_ON_DISABLED;
      break;

   case CIA_OPERATION_ENABLED:
      if (cmd == 0x0002) s_state = CIA_QUICK_STOP;
      else if (cmd == 0x0006) s_state = CIA_READY_TO_SWITCH_ON;
      else if (cmd == 0x0007) s_state = CIA_SWITCHED_ON;
      else if (cmd == 0x0000) s_state = CIA_SWITCH_ON_DISABLED;
      /* 0x0F keeps the drive enabled */
      break;

   case CIA_QUICK_STOP:
      if (cmd == 0x0000) s_state = CIA_SWITCH_ON_DISABLED;
      else if (cmd == 0x000F) s_state = CIA_OPERATION_ENABLED;
      break;

   case CIA_FAULT_REACTION:
      s_state = CIA_FAULT;
      break;

   case CIA_FAULT:
      if (faultReset) {
         obj0x603F = 0;                       /* clear error code */
         s_state = CIA_SWITCH_ON_DISABLED;
      }
      break;
   }
}

/* -------------------------------------------------------------------------
 *  application hooks - the motor control (FOC) plugs in here.
 *  Any hook may be NULL; the CiA402 layer then keeps the last value.
 * ---------------------------------------------------------------------- */
static BLDC_HOOKS s_hooks;

void Bldc_SetHooks(const BLDC_HOOKS *hooks)
{
   if (hooks != NULL) {
      s_hooks = *hooks;
   } else {
      memset(&s_hooks, 0, sizeof(s_hooks));
   }
}

/* -------------------------------------------------------------------------
 *  application hook, called from the SSC main loop
 * ---------------------------------------------------------------------- */
void App_EcatApplication(void)
{
   UINT16 cw = obj0x6040;
   INT8   mode = obj0x6060;

   runStateMachine(cw);
   s_prevControl = cw;

   /* a fault reported by the drive forces the CiA402 fault state */
   if (s_hooks.getFault != NULL) {
      UINT16 f = s_hooks.getFault();
      if (f != 0) {
         obj0x603F = f;
         if (s_state == CIA_OPERATION_ENABLED || s_state == CIA_SWITCHED_ON) {
            s_state = CIA_FAULT_REACTION;
         }
      }
   }

   obj0x6041 = buildStatusword();
   obj0x6061 = mode;

   gCiaState = (UINT16)s_state;
   gCiaMode  = (UINT16)(UINT8)mode;

   if (s_state == CIA_OPERATION_ENABLED) {
      if (s_hooks.enableOutput != NULL) s_hooks.enableOutput(1);

      switch (mode) {
      case MODE_CSP:
      case MODE_PP:
         if (s_hooks.setTargetPosition != NULL) s_hooks.setTargetPosition(obj0x607A);
         break;
      case MODE_CSV:
      case MODE_PV:
         if (s_hooks.setTargetVelocity != NULL) s_hooks.setTargetVelocity(obj0x60FF);
         break;
      case MODE_CST:
      case MODE_PT:
         if (s_hooks.setTargetTorque != NULL) s_hooks.setTargetTorque(obj0x6071);
         break;
      default:
         break;
      }
   } else {
      /* not enabled: command zero torque/velocity and drop the power stage */
      obj0x6071 = 0;
      obj0x60FF = 0;
      if (s_hooks.enableOutput != NULL) s_hooks.enableOutput(0);
   }

   /* feedback into the TxPDO objects */
   if (s_hooks.getPosition != NULL) obj0x6064 = s_hooks.getPosition();
   if (s_hooks.getVelocity != NULL) obj0x606C = s_hooks.getVelocity();
   if (s_hooks.getTorque   != NULL) obj0x6077 = s_hooks.getTorque();
}

/* -------------------------------------------------------------------------
 *  debug helpers (serial console and tests)
 * ---------------------------------------------------------------------- */
UINT16 Bldc_DebugControl(UINT16 cw)
{
   obj0x6040 = cw;
   App_EcatApplication();
   return obj0x6041;
}

UINT16 Bldc_GetState(void) { return (UINT16)s_state; }

/* -------------------------------------------------------------------------
 *  PDO lifecycle driven by the AL state that the ESC reports.
 *  The AX58100 handles the AL state machine itself once the PDI has written
 *  the AL status, so the SSC's AL_ControlInd() (and with it the PDO setup)
 *  never runs. Drive the mapping and the SM handlers from here instead.
 * ---------------------------------------------------------------------- */
extern UINT16 APPL_GenerateMapping(UINT16 *pIn, UINT16 *pOut);
extern UINT16 nPdInputSize;
extern UINT16 nPdOutputSize;
extern void   StartInputHandler(void);
extern void   StopInputHandler(void);
extern void   StartOutputHandler(void);
extern void   StopOutputHandler(void);

static UINT16 s_pdoReady = 0;

void Bldc_OnAlState(UINT16 state)
{
   if (state >= 4 && !s_pdoReady) {          /* SAFEOP or OP reached */
      UINT16 in = 0, out = 0;
      if (APPL_GenerateMapping(&in, &out) == 0) {
         nPdInputSize = in;
         nPdOutputSize = out;
         StartOutputHandler();
         StartInputHandler();
         s_pdoReady = 1;
      }
   } else if (state < 4 && s_pdoReady) {     /* back to PREOP/INIT */
      StopInputHandler();
      StopOutputHandler();
      s_pdoReady = 0;
   }
}

UINT16 Bldc_PdoReady(void) { return s_pdoReady; }

/* SSC internals (PROTO in ecatslv.h, not pulled in here) */
extern BOOL   bEscIntEnabled;
extern BOOL   bDcSyncActive;
extern BOOL   bEcatFirstOutputsReceived;
extern UINT16 nPdOutputSize;
extern UINT16 nPdInputSize;
extern BOOL   bInitFinished;

/* SSC sync state, as displayed by the "pdo" console command:
 *   out = { escInt, dcActive, firstOutputs, pdOut, pdIn, initFinished } */
void Bldc_DebugPdo(UINT16 *out)
{
   out[0] = bEscIntEnabled ? 1 : 0;
   out[1] = bDcSyncActive ? 1 : 0;
   out[2] = bEcatFirstOutputsReceived ? 1 : 0;
   out[3] = nPdOutputSize;
   out[4] = nPdInputSize;
   out[5] = bInitFinished ? 1 : 0;
}

/* Build one TxPDO frame through the real mapping function, so the test covers
 * objects -> APPL_InputMapping -> process data buffer. */
void Bldc_DebugInputs(UINT8 *buf16)
{
   App_EcatApplication();
   APPL_InputMapping((UINT16 *)buf16);
}

/* Inject a synthetic RxPDO frame (master -> slave) through the real mapping. */
void Bldc_DebugRx(uint16_t controlword, int8_t mode, int16_t targetTorque)
{
   UINT8 buf[16];
   memset(buf, 0, sizeof(buf));
   MEMCPY(buf + 0, &controlword, 2);   /* 0x6040 */
   MEMCPY(buf + 2, &mode, 1);          /* 0x6060 */
   MEMCPY(buf + 11, &targetTorque, 2); /* 0x6071 */
   APPL_OutputMapping((UINT16 *)buf);
   App_EcatApplication();
}

uint16_t Bldc_GetControlword(void) { return obj0x6040; }
int8_t   Bldc_GetMode(void) { return obj0x6060; }
int16_t  Bldc_GetTargetTorque(void) { return obj0x6071; }
