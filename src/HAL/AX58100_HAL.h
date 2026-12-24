/*
 * AX58100_HAL.h - ASIX AX58100 EtherCAT slave controller HAL (SPI PDI)
 *
 * Implementation of ArduinoEtherCAT_HAL for the AX58100.  Wiring (SPI pins,
 * IRQ, SYNC0/1, RSTn, EEP_DONE, SPI clock) is described by Config below.
 * The application fills Config: the library knows nothing about your board.
 *
 * Bus: 4-wire SPI, mode 3, MSB first, <= 47 MHz (4 MHz default, see Tread).
 * PDI_EMU must be strapped to GND (0 = MCU control), otherwise the SPI PDI
 * is not selected.
 *
 * SPI protocol (identical to Beckhoff ET1100 SPI):
 *   - 16 bit command word, MSB first:  [15:3] = register address, [2:0] = cmd
 *        0x02 = read, 0x04 = write
 *   - read : cmd word, then N bytes; the byte clocked in on MOSI for the LAST
 *            read byte must be 0xFF (end-of-read marker), the returned MISO
 *            bytes are the data (address auto-increments).
 *   - write: cmd word, then N data bytes.
 *   - CS must stay low for the whole frame; >= 40 ns between frames.
 *   - during the 2 command bytes MISO carries the AL event register (0x0220);
 *     this driver reads 0x0220 explicitly instead, which is equivalent.
 *
 * Limits: 2-byte addressing reaches 0x0000..0x1FFF, i.e. all ESC registers
 * plus the first 4 kB of the 8 kB process data RAM. The AX58100 also has a
 * 3-byte addressing mode for 0x2000..0x3FFF (function register mirror); it is
 * not implemented here.
 */
#ifndef AX58100_HAL_H
#define AX58100_HAL_H

#include <Arduino.h>
#include <SPI.h>
#include "../ArduinoEtherCATSlave.h"

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

class AX58100_HAL : public ArduinoEtherCAT_HAL {
 public:
  /* ---------------- AX58100 register map (subset) ----------------
   * NOTE: the identity block differs from the Beckhoff ET1100 layout:
   *   0x0000 Type (0xC8 on AX58100)      0x0004 FMMU count
   *   0x0001 Revision                    0x0005 SyncManager count
   *   0x0002 Build (2 bytes, not 4)      0x0006 RAM size in kB
   *   0x0008 ESC features (2 bytes)      0x0007 port descriptor
   */
  static const uint16_t REG_TYPE            = 0x0000;  // 1  ESC type (0xC8 = AX58100)
  static const uint16_t REG_REVISION        = 0x0001;  // 1  ESC revision
  static const uint16_t REG_BUILD           = 0x0002;  // 2  build
  static const uint16_t REG_FMMU_COUNT      = 0x0004;  // 1  number of FMMUs
  static const uint16_t REG_SM_COUNT        = 0x0005;  // 1  number of sync managers
  static const uint16_t REG_RAM_SIZE        = 0x0006;  // 1  DPRAM size in kB
  static const uint16_t REG_PORT_DESC       = 0x0007;  // 1  port descriptor
  static const uint16_t REG_FEATURES        = 0x0008;  // 2  ESC features
  static const uint16_t REG_STATION_ALIAS   = 0x0012;  // 2  configured station alias
  static const uint16_t REG_DL_STATUS       = 0x0110;  // 2  ESC DL status (link/comm)
  static const uint16_t REG_PDI_CONTROL     = 0x0140;  // 1  0x05 = SPI slave PDI
  static const uint16_t REG_ESC_CONFIG      = 0x0141;  // 1  bit0 = device emulation
  static const uint16_t REG_PDI_CONFIG      = 0x0150;  // 1  SPI mode / IRQ polarity
  static const uint16_t REG_WD_DIVIDER      = 0x0400;  // 2  watchdog divider
  static const uint16_t REG_WD_PDI          = 0x0410;  // 2  watchdog time PDI
  static const uint16_t REG_WD_PD           = 0x0420;  // 2  watchdog time process data
  static const uint16_t REG_WD_STATUS       = 0x0440;  // 2  watchdog status
  static const uint16_t REG_SM              = 0x0800;  // 8 x 8 bytes sync manager
  static const uint16_t REG_DC_SYSTEM_TIME  = 0x0910;  // 8  DC system time
  static const uint16_t REG_DC_STATUS       = 0x0980;  // 2  DC status

  /* ---------------- SPI command bits ---------------- */
  static const uint8_t CMD_READ  = 0x02;
  static const uint8_t CMD_WRITE = 0x04;

  /* ---------------- configuration ---------------- */
  struct Config {
    SPIClass *spi;      // usually &SPI
    int8_t pinSCK;
    int8_t pinMISO;
    int8_t pinMOSI;
    int8_t pinCS;
    int8_t pinIRQ;      // SINT, -1 if not connected
    int8_t pinSYNC0;    // -1 if not connected
    int8_t pinSYNC1;    // -1 if not connected
    int8_t pinRST;      // RSTn, -1 if not connected
    int8_t pinEEP_DONE; // EEP_DONE, -1 if not connected
    uint32_t clockHz;   // 4 MHz default: meets the 240 ns Tread of the AX58100

    Config()
        : spi(&SPI),
          pinSCK(-1),
          pinMISO(-1),
          pinMOSI(-1),
          pinCS(-1),
          pinIRQ(-1),
          pinSYNC0(-1),
          pinSYNC1(-1),
          pinRST(-1),
          pinEEP_DONE(-1),
          clockHz(4000000) {}
  };

  AX58100_HAL();                             // default: call config() before begin()
  explicit AX58100_HAL(const Config &cfg);   // begin() then uses this wiring

  /* Pin-list form: bus, SCK, MOSI, MISO, CS, then the optional signals
   * (IRQ, SYNC0, SYNC1, RSTn, EEP_DONE; -1 = not wired) and the SPI clock. */
  AX58100_HAL(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso, int8_t cs,
              int8_t irq = -1, int8_t sync0 = -1, int8_t sync1 = -1,
              int8_t rst = -1, int8_t eepDone = -1, uint32_t clockHz = 4000000);

  /* Late configuration (default-constructed form): call before begin(). */
  void config(const Config &cfg);
  void config(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso, int8_t cs,
              int8_t irq = -1, int8_t sync0 = -1, int8_t sync1 = -1,
              int8_t rst = -1, int8_t eepDone = -1, uint32_t clockHz = 4000000);

  const char *name() const override { return "AX58100"; }
  bool begin() override;                  // uses the stored Config

  // Bring the SPI PDI up. Returns false if the ESC does not answer.
  // The SPI mode (3/0/1/2) is auto-detected, because it is dictated by the
  // "SPI mode" field of the EEPROM PDI configuration (byte 0x02, bits 1:0).
  bool begin(const Config &cfg, uint32_t probeTimeoutMs = 300);
  bool begin(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso, int8_t cs,
             int8_t irq = -1, int8_t sync0 = -1, int8_t sync1 = -1,
             int8_t rst = -1, int8_t eepDone = -1, uint32_t clockHz = 4000000);

  bool isReady() const { return _ready; }
  uint8_t spiMode() const { return _spiMode; }
  uint32_t spiClock() const { return _clockHz; }

  /* ---------------- raw register access (little endian) ---------------- */
  uint8_t  read8(uint16_t addr);
  uint16_t read16(uint16_t addr);
  uint32_t read32(uint16_t addr);
  void     readBlock(uint16_t addr, void *dst, uint16_t len);

  void write8(uint16_t addr, uint8_t value);
  void write16(uint16_t addr, uint16_t value);
  void write32(uint16_t addr, uint32_t value);
  void writeBlock(uint16_t addr, const void *src, uint16_t len);

  /* ---------------- identity / status ---------------- */
  uint8_t  type();
  uint8_t  revision();
  uint32_t build();
  uint16_t features();
  uint8_t  fmmuCount();
  uint8_t  smCount();
  uint8_t  ramSizeKb();
  uint8_t  portDescriptor();
  uint8_t  pdiControl();     // 0x05 = SPI slave, 0x00 = PDI disabled
  uint8_t  escConfig();
  uint16_t dlStatus();
  bool     linkUp(uint8_t port);      // port 0..2
  bool     commUp(uint8_t port);
  uint16_t alControl();
  uint16_t alStatus();
  uint16_t alStatusCode();
  uint8_t  alState();                 // low nibble of AL status

  /* ---------------- AL state handling ---------------- */
  // Write AL control and wait until the ESC (or the slave stack) reports the
  // requested state. Only useful for standalone tests: as soon as an EtherCAT
  // master is connected it owns the AL state machine.
  bool requestState(uint8_t state, uint16_t timeoutMs = 1000);

  /* ---------------- interrupts ---------------- */
  void attachEventCallback(void (*cb)(uint32_t event, void *ctx), void *ctx = nullptr);
  void enableAlEventIrq(uint32_t mask = 0x0000007F);
  void disableAlEventIrq();
  uint32_t alEventMask();
  uint32_t alEvent();        // reading clears the event bits
  void poll();               // call from loop(): dispatch deferred IRQ events
  uint32_t irqCount();
  uint32_t sync0Count();
  uint32_t sync1Count();

  /* ---------------- distributed clocks ---------------- */
  uint64_t systemTime();
  uint16_t dcStatus();

  /* ---------------- reset / EEPROM readiness ---------------- */
  // Pulse RSTn low. No-op if pinRST was not configured.
  void hardReset(uint16_t lowUs = 1000);
  // EEP_DONE high, or - if that pin is not wired - bit 12 of 0x0502 clear.
  bool eepromReady();
  bool waitEepromReady(uint32_t timeoutMs = 50);
  // Raw EEPROM status word (0x0502): bit11 CRC, bit12 not-loaded, bit13 ACK,
  // bit14 write error, bit15 busy.
  uint16_t eepromStatusWord();

  /* RSTn line: holdReset(true) parks the ESC in reset so the MCU can own the
   * SII EEPROM's I2C bus; holdReset(false) lets it reload. */
  bool     holdReset(bool assertReset) override;
  bool     resetAvailable() const override;
  int8_t   eepromDoneLevel() override;     // EEP_DONE pin level, -1 = not wired

  /* ---------------- EEPROM (SII) ---------------- */
  uint32_t eepromReadDWord(uint16_t wordAddr);
  uint16_t eepromReadWord(uint16_t wordAddr);
  bool     eepromReadWords(uint16_t wordAddr, uint16_t *dst, uint16_t count);
  uint16_t eepromStatus();
  uint32_t vendorId();
  uint32_t productCode();
  uint32_t deviceRevision();
  uint32_t serialNumber();
  bool     eepromBlank();     // true when the SII looks unprogrammed

  /* SII EEPROM through the ESC's own interface (0x0500..0x050F).
   * The EtherCAT master owns the EEPROM; it must offer control to the PDI
   * (0x0500[0] = 1) before the PDI may take it (0x0501[0] = 1). Without a
   * master these return false and the caller has to fall back to direct I2C
   * with the ESC held in reset. */
  bool     eepromOfferedToPdi();
  bool     eepromAcquire();
  void     eepromRelease();

  /* ---------------- diagnostics ---------------- */
  void printInfo(Stream &out);
  void printEepromInfo(Stream &out);
  bool ramTest(uint16_t addr = REG_DPRAM, uint16_t len = 128, Stream *out = nullptr);

 private:
  bool probe(uint32_t timeoutMs);
  bool signatureOk();
  void sendCommand(uint16_t addr, uint8_t cmd);
  void beginFrame();
  void endFrame();

  static void IRAM_ATTR irqThunk();
  static void IRAM_ATTR sync0Thunk();
  static void IRAM_ATTR sync1Thunk();

  static AX58100_HAL *_instance;

  SPIClass   *_spi;
  SPISettings _settings;
  Config      _cfg;
  uint32_t    _clockHz;
  uint8_t     _spiMode;
  bool        _ready;
  uint8_t     _eepromShift;   // 0 = word addressing, 1 = byte addressing

  void (*_eventCb)(uint32_t event, void *ctx);
  void *_eventCtx;

  volatile bool     _irqFlag;
  volatile uint32_t _irqCount;
  volatile uint32_t _sync0Count;
  volatile uint32_t _sync1Count;
};

#endif  // AX58100_HAL_H
