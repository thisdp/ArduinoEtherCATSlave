/*
 * bldc_app.h - CiA402 application layer interfaces.
 *
 * The motor control (FOC) plugs into the drive through BLDC_HOOKS, so the
 * CiA402 state machine and the PDO mapping stay independent of the motor code.
 */
#ifndef BLDC_APP_H
#define BLDC_APP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  void (*setTargetTorque)(int16_t q);      /* 0x6071 */
  void (*setTargetPosition)(int32_t p);    /* 0x607A */
  void (*setTargetVelocity)(int32_t v);    /* 0x60FF */
  int32_t (*getPosition)(void);            /* -> 0x6064 */
  int32_t (*getVelocity)(void);            /* -> 0x606C */
  int16_t (*getTorque)(void);              /* -> 0x6077 */
  uint16_t (*getFault)(void);              /* -> 0x603F, 0 = OK */
  void (*enableOutput)(int on);            /* power stage */
} BLDC_HOOKS;

void Bldc_SetHooks(const BLDC_HOOKS *hooks);

/* debug helpers used by the serial console */
uint16_t Bldc_DebugControl(uint16_t cw);
uint16_t Bldc_GetState(void);
void Bldc_DebugInputs(uint8_t *buf16);
void Bldc_DebugPdo(uint16_t *out);
void Bldc_OnAlState(uint16_t state);
uint16_t Bldc_PdoReady(void);
void Bldc_DebugRx(uint16_t controlword, int8_t mode, int16_t targetTorque);
uint16_t Bldc_GetControlword(void);
int8_t Bldc_GetMode(void);
int16_t Bldc_GetTargetTorque(void);

#ifdef __cplusplus
}
#endif

#endif  // BLDC_APP_H
