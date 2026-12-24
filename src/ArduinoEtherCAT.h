/*
 * ArduinoEtherCAT.h - EtherCAT slave controller front-end + HAL interface.
 *
 * Usage:
 *
 *     AEC_AX58100_HAL ax58100;          // chip specific HAL (SPI PDI quirks)
 *     ArduinoEtherCAT esc(ax58100);     // chip independent object the app uses
 *     Board board(esc);
 *
 * `ArduinoEtherCAT` is a concrete class: it takes any ArduinoEtherCAT_HAL
 * implementation in its constructor and forwards every call to it.  To change
 * the chip, write another HAL class (e.g. AEC_LAN9252_HAL) and replace the
 * first line only; the rest of the application sees the same esc object.
 *
 * The register map (0x0000..0xFFFF), AL states/events and the SII handshake
 * are defined by ETG.1000; their constants live in ArduinoEtherCAT_HAL.
 */
#ifndef ARDUINO_ETHERCAT_H
#define ARDUINO_ETHERCAT_H

#include <Arduino.h>

/* =====================================================================
 *  ArduinoEtherCAT_HAL - implemented by each chip specific driver
 * ===================================================================== */
class ArduinoEtherCAT_HAL {
 public:
  /* ---------------- AL states (low nibble of 0x0130) ---------------- */
  enum AlState : uint8_t {
    ST_INIT   = 0x01,
    ST_PREOP  = 0x02,
    ST_BOOT   = 0x03,
    ST_SAFEOP = 0x04,
    ST_OP     = 0x08,
  };

  /* ---------------- AL event bits (0x0220) ---------------- */
  static const uint32_t EV_AL_CONTROL = 0x00000001;
  static const uint32_t EV_DC_LATCH   = 0x00000002;
  static const uint32_t EV_SM0        = 0x00000004;
  static const uint32_t EV_SM1        = 0x00000008;
  static const uint32_t EV_SM2        = 0x00000010;
  static const uint32_t EV_SM3        = 0x00000020;
  static const uint32_t EV_EEPROM     = 0x00000040;

  /* ---------------- ETG standard register addresses ---------------- */
  static const uint16_t REG_AL_CONTROL     = 0x0120;
  static const uint16_t REG_AL_STATUS      = 0x0130;
  static const uint16_t REG_AL_STATUS_CODE = 0x0134;
  static const uint16_t REG_AL_EVENT_MASK  = 0x0204;
  static const uint16_t REG_AL_EVENT       = 0x0220;
  static const uint16_t REG_EEPROM_CFG     = 0x0500;  // 1 byte, EEPROM config
  static const uint16_t REG_EEPROM_CTRL    = 0x0502;  // 2 bytes control/status
  static const uint16_t REG_EEPROM_ADDR    = 0x0504;  // 4 bytes word address
  static const uint16_t REG_EEPROM_DATA    = 0x0508;  // 4 bytes data
  static const uint16_t REG_DPRAM          = 0x1000;

  virtual ~ArduinoEtherCAT_HAL() = default;

  /* ---------------- identity ---------------- */
  virtual const char *name() const = 0;    /* e.g. "AX58100" */

  /* ---------------- lifecycle ---------------- */
  virtual bool begin() = 0;                /* probe + configure the bus */
  virtual bool isReady() const = 0;
  virtual void hardReset(uint16_t lowUs = 1000) = 0;
  virtual bool holdReset(bool assertReset) = 0;
  virtual bool resetAvailable() const = 0;

  /* ---------------- register / DPRAM access (little endian) ---------------- */
  virtual uint8_t  read8(uint16_t addr) = 0;
  virtual uint16_t read16(uint16_t addr) = 0;
  virtual uint32_t read32(uint16_t addr) = 0;
  virtual void     readBlock(uint16_t addr, void *dst, uint16_t len) = 0;
  virtual void     write8(uint16_t addr, uint8_t value) = 0;
  virtual void     write16(uint16_t addr, uint16_t value) = 0;
  virtual void     write32(uint16_t addr, uint32_t value) = 0;
  virtual void     writeBlock(uint16_t addr, const void *src, uint16_t len) = 0;

  /* ---------------- AL state ---------------- */
  virtual uint16_t alControl() = 0;
  virtual uint16_t alStatus() = 0;
  virtual uint16_t alStatusCode() = 0;
  virtual uint8_t  alState() = 0;
  static const char *stateName(uint8_t state);

  /* ---------------- data link / ports ---------------- */
  virtual uint16_t dlStatus() = 0;              /* 0x0110 */
  virtual bool     linkUp(uint8_t port) = 0;    /* port 0..2 */

  /* ---------------- interrupts / AL events ---------------- */
  virtual void attachEventCallback(void (*cb)(uint32_t event, void *ctx),
                                   void *ctx = nullptr) = 0;
  virtual void enableAlEventIrq(uint32_t mask = 0x0000007F) = 0;
  virtual void disableAlEventIrq() = 0;
  virtual uint32_t alEventMask() = 0;
  virtual uint32_t alEvent() = 0;      /* reading clears the event bits */
  virtual void poll() = 0;
  virtual uint32_t irqCount() = 0;
  virtual uint32_t sync0Count() = 0;
  virtual uint32_t sync1Count() = 0;

  /* ---------------- distributed clocks ---------------- */
  virtual uint64_t systemTime() = 0;
  virtual uint16_t dcStatus() = 0;

  /* ---------------- SII EEPROM (via the ESC's own interface) ---------------- */
  virtual bool     eepromReady() = 0;
  virtual bool     waitEepromReady(uint32_t timeoutMs = 50) = 0;
  virtual int8_t   eepromDoneLevel() = 0;   /* EEP_DONE pin: 1/0, -1 not wired */
  virtual bool     eepromOfferedToPdi() = 0;
  virtual bool     eepromAcquire() = 0;
  virtual void     eepromRelease() = 0;
  virtual uint16_t eepromReadWord(uint16_t wordAddr) = 0;
  virtual bool     eepromReadWords(uint16_t wordAddr, uint16_t *dst, uint16_t count) = 0;

  /* ---------------- diagnostics ---------------- */
  virtual void printInfo(Stream &out) = 0;
  virtual bool ramTest(uint16_t addr = REG_DPRAM, uint16_t len = 128,
                       Stream *out = nullptr) = 0;
};

/* =====================================================================
 *  ArduinoEtherCAT - the object the application uses
 *
 *  A thin concrete front-end: every call is forwarded to the HAL instance
 *  passed to the constructor.  It is also the instance the C-only SSC bridge
 *  (escbr_*) talks to (see ArduinoEtherCAT::active()).
 * ===================================================================== */
class ArduinoEtherCAT : public ArduinoEtherCAT_HAL {
 public:
  explicit ArduinoEtherCAT(ArduinoEtherCAT_HAL &hal);
  ArduinoEtherCAT_HAL &hal() { return *_hal; }
  const ArduinoEtherCAT_HAL &hal() const { return *_hal; }

  const char *name() const override { return _hal->name(); }
  bool begin() override { return _hal->begin(); }
  bool isReady() const override { return _hal->isReady(); }
  void hardReset(uint16_t lowUs = 1000) override { _hal->hardReset(lowUs); }
  bool holdReset(bool assertReset) override { return _hal->holdReset(assertReset); }
  bool resetAvailable() const override { return _hal->resetAvailable(); }

  uint8_t  read8(uint16_t addr) override { return _hal->read8(addr); }
  uint16_t read16(uint16_t addr) override { return _hal->read16(addr); }
  uint32_t read32(uint16_t addr) override { return _hal->read32(addr); }
  void readBlock(uint16_t addr, void *dst, uint16_t len) override {
    _hal->readBlock(addr, dst, len);
  }
  void write8(uint16_t addr, uint8_t value) override { _hal->write8(addr, value); }
  void write16(uint16_t addr, uint16_t value) override { _hal->write16(addr, value); }
  void write32(uint16_t addr, uint32_t value) override { _hal->write32(addr, value); }
  void writeBlock(uint16_t addr, const void *src, uint16_t len) override {
    _hal->writeBlock(addr, src, len);
  }

  uint16_t alControl() override { return _hal->alControl(); }
  uint16_t alStatus() override { return _hal->alStatus(); }
  uint16_t alStatusCode() override { return _hal->alStatusCode(); }
  uint8_t alState() override { return _hal->alState(); }

  uint16_t dlStatus() override { return _hal->dlStatus(); }
  bool linkUp(uint8_t port) override { return _hal->linkUp(port); }

  void attachEventCallback(void (*cb)(uint32_t event, void *ctx),
                           void *ctx = nullptr) override {
    _hal->attachEventCallback(cb, ctx);
  }
  void enableAlEventIrq(uint32_t mask = 0x0000007F) override {
    _hal->enableAlEventIrq(mask);
  }
  void disableAlEventIrq() override { _hal->disableAlEventIrq(); }
  uint32_t alEventMask() override { return _hal->alEventMask(); }
  uint32_t alEvent() override { return _hal->alEvent(); }
  void poll() override { _hal->poll(); }
  uint32_t irqCount() override { return _hal->irqCount(); }
  uint32_t sync0Count() override { return _hal->sync0Count(); }
  uint32_t sync1Count() override { return _hal->sync1Count(); }

  uint64_t systemTime() override { return _hal->systemTime(); }
  uint16_t dcStatus() override { return _hal->dcStatus(); }

  bool eepromReady() override { return _hal->eepromReady(); }
  bool waitEepromReady(uint32_t timeoutMs = 50) override {
    return _hal->waitEepromReady(timeoutMs);
  }
  int8_t eepromDoneLevel() override { return _hal->eepromDoneLevel(); }
  bool eepromOfferedToPdi() override { return _hal->eepromOfferedToPdi(); }
  bool eepromAcquire() override { return _hal->eepromAcquire(); }
  void eepromRelease() override { _hal->eepromRelease(); }
  uint16_t eepromReadWord(uint16_t wordAddr) override {
    return _hal->eepromReadWord(wordAddr);
  }
  bool eepromReadWords(uint16_t wordAddr, uint16_t *dst, uint16_t count) override {
    return _hal->eepromReadWords(wordAddr, dst, count);
  }

  void printInfo(Stream &out) override { _hal->printInfo(out); }
  bool ramTest(uint16_t addr = REG_DPRAM, uint16_t len = 128,
               Stream *out = nullptr) override {
    return _hal->ramTest(addr, len, out);
  }

  /* The instance the C-only SSC bridge (escbr_*) talks to.  Set by the
   * constructor: one ArduinoEtherCAT front-end per system. */
  static ArduinoEtherCAT *active() { return _active; }
  static void setActive(ArduinoEtherCAT *esc) { _active = esc; }

 private:
  ArduinoEtherCAT_HAL *_hal;
  static ArduinoEtherCAT *_active;
};

#endif  // ARDUINO_ETHERCAT_H
