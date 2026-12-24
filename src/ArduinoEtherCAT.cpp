/*
 * ArduinoEtherCAT.cpp - shared code of the EtherCAT front-end / HAL.
 *
 * ArduinoEtherCAT is a thin concrete class: every call is forwarded to the
 * ArduinoEtherCAT_HAL (chip driver) passed to its constructor (the forwarding
 * methods are inline in ArduinoEtherCAT.h).  Only bookkeeping lives here.
 */
#include "ArduinoEtherCAT.h"

ArduinoEtherCAT *ArduinoEtherCAT::_active = nullptr;

/* Constructor: remember the HAL, and become the instance the C-only SSC
 * bridge (escbr_*) talks to.  One ArduinoEtherCAT object per system. */
ArduinoEtherCAT::ArduinoEtherCAT(ArduinoEtherCAT_HAL &hal)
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
