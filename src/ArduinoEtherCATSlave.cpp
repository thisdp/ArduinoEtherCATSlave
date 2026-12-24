/*
 * ArduinoEtherCATSlave.cpp - the user-facing EtherCAT slave object.
 *
 * ArduinoEtherCATSlave does two things in one class:
 *
 *   1. Front-end to the ArduinoEtherCAT_HAL passed to its constructor
 *      (register / DPRAM access, AL state, events, DC, SII EEPROM ...).
 *      Those methods are inline forwarders in the header.
 *   2. The Beckhoff SSC protocol-stack lifecycle:
 *        begin() -> HAL probe + MainInit()
 *        tick()  -> ECAT_CheckTimer() + state callback + MainLoop()
 *        isr()   -> PDI_Isr()
 *        state() -> filtered AL state
 *
 * This file is also the SSC hardware layer - the C functions the stack calls
 * itself: HW_Init(), HW_EscRead/Write(), HW_GetALEventRegister(),
 * HW_GetTimer() ...  They reach this instance through active().
 *
 * The vendor stack files in ssc/ are untouched; this is the only place where
 * the stack meets the rest of the sketch.
 */
#include "ArduinoEtherCATSlave.h"

#include <esp_timer.h>

/* ---- SSC hardware-layer types and prototypes (plain C headers) ---- */
#define _EL9800HW_ 1
extern "C" {
#include "ssc/ecat_def.h"
#include "ssc/esc.h"
#include "ssc/el9800hw.h"
}

/* ---- SSC entry points (defined in ssc/, plain C) ---- */
extern "C" {
unsigned short MainInit(void);
void MainLoop(void);
void ECAT_CheckTimer(void);
void PDI_Isr(void);
}

ArduinoEtherCATSlave *ArduinoEtherCATSlave::_active = nullptr;

/* Constructor: remember the HAL, and become the instance the SSC hardware
 * layer talks to.  One ArduinoEtherCATSlave object per system. */
ArduinoEtherCATSlave::ArduinoEtherCATSlave(ArduinoEtherCAT_HAL &hal)
    : _hal(&hal) {
  _active = this;
}

const char *ArduinoEtherCAT_HAL::stateName(uint8_t state) {
  switch (state) {
    case ST_INIT:   return "INIT";
    case ST_PREOP:  return "PREOP";
    case ST_SAFEOP: return "SAFEOP";
    case ST_OP:     return "OP";
    default:        return "?";
  }
}

/* ===================================================================== */
/*  SSC lifecycle                                                        */
/* ===================================================================== */

bool ArduinoEtherCATSlave::begin() {
  if (!_hal->begin()) return false;      // probe the chip HAL (SPI etc.)

  unsigned short rc = MainInit();        // initialise the SSC stack
  started_ = (rc == 0);
  lastState_ = 0xFF;

  if (started_) {
    /* publish the initial state so the application sees a transition */
    lastState_ = state();
    if (stateCb_ != nullptr) stateCb_(lastState_, stateCtx_);
  }
  return started_;
}

void ArduinoEtherCATSlave::tick() {
  if (!started_) return;

  ECAT_CheckTimer();

  uint8_t st = state();
  if (st != lastState_) {
    lastState_ = st;
    if (st != 0 && stateCb_ != nullptr) stateCb_(st, stateCtx_);
  }

  MainLoop();
}

void ArduinoEtherCATSlave::isr() {
  if (!started_) return;
  PDI_Isr();
}

uint8_t ArduinoEtherCATSlave::state() const {
  uint8_t st = static_cast<uint8_t>(_hal->alStatus() & 0x0F);
  /* While the ESC is held in reset (or right after it) the register reads
   * garbage; report "unknown" instead of passing it on as a state. */
  if (st != ST_INIT && st != ST_PREOP && st != ST_SAFEOP && st != ST_OP) return 0;
  return st;
}

/* ===================================================================== */
/*  SSC hardware layer: the C functions the stack calls                  */
/* ===================================================================== */

static ArduinoEtherCATSlave *activeEsc() { return ArduinoEtherCATSlave::active(); }

extern "C" {

/* Free running microsecond counter (ECAT_TIMER_INC_P_MS = 1000). */
uint32_t HW_GetTimer(void) { return (uint32_t)esp_timer_get_time(); }

/* Called once by MainInit(). Return 0 on success. */
UINT8 HW_Init(void) {
  ArduinoEtherCATSlave *esc = activeEsc();
  if (esc == nullptr || !esc->isReady()) return 1;

  /* the PDI must be configured as SPI slave (EEPROM byte 0x00 = 0x05) */
  UINT8 pdi = 0;
  esc->readBlock(ESC_PDI_CONTROL_OFFSET, &pdi, 1);
  return pdi == 0x05 ? 0 : 1;
}

void HW_Release(void) {}

/* AL event register (0x0220).  The value is delivered little endian; the
 * SSC applies SWAPWORD() to it itself. */
UINT16 HW_GetALEventRegister(void) {
  UINT16 v = 0;
  ArduinoEtherCATSlave *esc = activeEsc();
  if (esc != nullptr) esc->readBlock(ESC_AL_EVENT_OFFSET, (uint8_t *)&v, 2);
  return v;
}

UINT16 HW_GetALEventRegister_Isr(void) { return HW_GetALEventRegister(); }

/* ESC access.  Len is in bytes, Address is the ESC byte address. */
void HW_EscRead(MEM_ADDR *pData, UINT16 Address, UINT16 Len) {
  ArduinoEtherCATSlave *esc = activeEsc();
  if (esc != nullptr) esc->readBlock(Address, (uint8_t *)pData, Len);
}

void HW_EscReadIsr(MEM_ADDR *pData, UINT16 Address, UINT16 Len) {
  HW_EscRead(pData, Address, Len);
}

void HW_EscWrite(MEM_ADDR *pData, UINT16 Address, UINT16 Len) {
  ArduinoEtherCATSlave *esc = activeEsc();
  if (esc != nullptr) esc->writeBlock(Address, (const uint8_t *)pData, Len);
}

void HW_EscWriteIsr(MEM_ADDR *pData, UINT16 Address, UINT16 Len) {
  HW_EscWrite(pData, Address, Len);
}

}  // extern "C"
