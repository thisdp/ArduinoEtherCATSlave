/*
 * LAN9252_HAL.h - Microchip LAN9252 EtherCAT Slave Controller HAL (SPI PDI)
 *
 * Implementation of ArduinoEtherCAT_HAL for the LAN9252.  Wiring and SPI clock
 * are described by Config (the application fills it, like AX58100_HAL).
 *
 * Unlike the AX58100, the LAN9252 does not map the ESC registers / process RAM
 * directly into the SPI address space.  They are reached through the
 * "EtherCAT CSR interface" and the process-RAM FIFOs in the directly
 * addressable system CSRs:
 *
 *   ECAT_CSR_DATA          0x300  32-bit data
 *   ECAT_CSR_CMD           0x304  busy | r/w | size | addr
 *   ECAT_PRAM_RD_ADDR_LEN  0x308   / ECAT_PRAM_RD_CMD 0x30C / FIFO 0x000
 *   ECAT_PRAM_WR_ADDR_LEN  0x310   / ECAT_PRAM_WR_CMD 0x314 / FIFO 0x020
 *
 * SPI bus protocol (datasheet ch. 10):
 *   - mode 0, MSB first for instruction and address; data bytes little endian
 *   - WRITE  0x02: instruction, 2 address bytes, data bytes
 *   - READ   0x03: instruction, 2 address bytes, data bytes out (<= 30 MHz)
 *   - address[15:14] selects auto increment/decrement for continued clocking;
 *     this driver does single 32-bit transfers at fixed addresses and does
 *     not use it.
 *
 * ESC memory: ESC core CSRs 0x0000..0x0FFF (indirect), process RAM
 * 0x1000..0x1FFF (4 kB, via the FIFOs).
 *
 * Note: the LAN9252 has no EEP_DONE output, so eepromDoneLevel() is always -1.
 */
#ifndef LAN9252_HAL_H
#define LAN9252_HAL_H

#include <Arduino.h>
#include <SPI.h>
#include "../ArduinoEtherCATSlave.h"

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

class LAN9252_HAL : public ArduinoEtherCAT_HAL {
 public:
  /* ---------------- configuration ---------------- */
  struct Config {
    SPIClass *spi;       // usually &SPI
    int8_t pinSCK;
    int8_t pinMOSI;
    int8_t pinMISO;
    int8_t pinCS;
    int8_t pinIRQ;       // IRQ, -1 if not connected
    int8_t pinSYNC0;     // -1 if not connected
    int8_t pinSYNC1;     // -1 if not connected
    int8_t pinRST;       // RST#, -1 if not connected
    uint32_t clockHz;    // READ opcode is limited to 30 MHz; 4 MHz default

    Config()
        : spi(&SPI),
          pinSCK(-1),
          pinMOSI(-1),
          pinMISO(-1),
          pinCS(-1),
          pinIRQ(-1),
          pinSYNC0(-1),
          pinSYNC1(-1),
          pinRST(-1),
          clockHz(4000000) {}
  };

  LAN9252_HAL();
  explicit LAN9252_HAL(const Config &cfg);

  /* Pin-list form: bus, SCK, MOSI, MISO, CS, then the optional signals
   * (IRQ, SYNC0, SYNC1, RST#; -1 = not wired) and the SPI clock. */
  LAN9252_HAL(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso, int8_t cs,
              int8_t irq = -1, int8_t sync0 = -1, int8_t sync1 = -1,
              int8_t rst = -1, uint32_t clockHz = 4000000);

  void config(const Config &cfg);
  void config(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso, int8_t cs,
              int8_t irq = -1, int8_t sync0 = -1, int8_t sync1 = -1,
              int8_t rst = -1, uint32_t clockHz = 4000000);

  const char *name() const override { return "LAN9252"; }
  bool begin() override;
  bool isReady() const override { return _ready; }

  void hardReset(uint16_t lowUs = 1000) override;
  bool holdReset(bool assertReset) override;
  bool resetAvailable() const override { return _cfg.pinRST >= 0; }

  /* ---------------- register / DPRAM access ---------------- */
  uint8_t  read8(uint16_t addr) override;
  uint16_t read16(uint16_t addr) override;
  uint32_t read32(uint16_t addr) override;
  void     readBlock(uint16_t addr, void *dst, uint16_t len) override;
  void     write8(uint16_t addr, uint8_t value) override;
  void     write16(uint16_t addr, uint16_t value) override;
  void     write32(uint16_t addr, uint32_t value) override;
  void     writeBlock(uint16_t addr, const void *src, uint16_t len) override;

  /* ---------------- AL state / link ---------------- */
  uint16_t alControl() override { return read16(REG_AL_CONTROL); }
  uint16_t alStatus() override { return read16(REG_AL_STATUS); }
  uint16_t alStatusCode() override { return read16(REG_AL_STATUS_CODE); }
  uint8_t  alState() override { return (uint8_t)(alStatus() & 0x0F); }

  uint16_t dlStatus() override { return read16(0x0110); }
  bool linkUp(uint8_t port) override;
  bool commUp(uint8_t port);

  /* ---------------- interrupts / AL events ---------------- */
  void attachEventCallback(void (*cb)(uint32_t event, void *ctx),
                           void *ctx = nullptr) override;
  void enableAlEventIrq(uint32_t mask = 0x0000007F) override;
  void disableAlEventIrq() override;
  uint32_t alEventMask() override { return read32(REG_AL_EVENT_MASK); }
  uint32_t alEvent() override { return read32(REG_AL_EVENT); }
  void poll() override;
  uint32_t irqCount() override { return _irqCount; }
  uint32_t sync0Count() override { return _sync0Count; }
  uint32_t sync1Count() override { return _sync1Count; }

  /* ---------------- distributed clocks ---------------- */
  uint64_t systemTime() override;
  uint16_t dcStatus() override { return read16(0x0980); }

  /* ---------------- SII EEPROM (ESC CSR 0x0500..0x050F) ---------------- */
  bool eepromReady() override;
  bool waitEepromReady(uint32_t timeoutMs = 50) override;
  int8_t eepromDoneLevel() override { return -1; }  // LAN9252 has no EEP_DONE
  bool eepromOfferedToPdi() override;
  bool eepromAcquire() override;
  void eepromRelease() override;
  uint16_t eepromReadWord(uint16_t wordAddr) override;
  bool eepromReadWords(uint16_t wordAddr, uint16_t *dst, uint16_t count) override;

  /* ---------------- diagnostics ---------------- */
  void printInfo(Stream &out) override;
  bool ramTest(uint16_t addr = REG_DPRAM, uint16_t len = 128,
               Stream *out = nullptr) override;

  uint8_t  type() { return read8(0x0000); }
  uint8_t  revision() { return read8(0x0001); }
  uint16_t build() { return read16(0x0002); }
  uint16_t features() { return read16(0x0008); }
  uint8_t  fmmuCount() { return read8(0x0004); }
  uint8_t  smCount() { return read8(0x0005); }
  uint8_t  ramSizeKb() { return read8(0x0006); }
  uint8_t  portDescriptor() { return read8(0x0007); }
  uint8_t  pdiControl() { return read8(0x0140); }
  uint16_t eepromStatusWord() { return read16(REG_EEPROM_CTRL); }

 private:
  /* ---------------- SPI system CSR access ---------------- */
  uint32_t sysRead32(uint16_t addr);
  void     sysWrite32(uint16_t addr, uint32_t value);

  /* ---- EtherCAT CSR interface (0x300 / 0x304) ---- */
  bool escCsrRead(uint16_t addr, uint8_t size, uint32_t *out);
  bool escCsrWrite(uint16_t addr, uint8_t size, uint32_t value);

  /* ---- process RAM FIFOs ---- */
  bool pramRead(uint16_t addr, uint8_t *dst, uint16_t len);
  bool pramWrite(uint16_t addr, const uint8_t *src, uint16_t len);

  static void IRAM_ATTR irqThunk();
  static void IRAM_ATTR sync0Thunk();
  static void IRAM_ATTR sync1Thunk();
  static LAN9252_HAL *_instance;

  SPIClass *_spi;
  Config    _cfg;
  uint32_t  _clockHz;
  bool      _ready;

  void (*_eventCb)(uint32_t event, void *ctx);
  void *_eventCtx;

  volatile bool     _irqFlag;
  volatile uint32_t _irqCount;
  volatile uint32_t _sync0Count;
  volatile uint32_t _sync1Count;
};

#endif  // LAN9252_HAL_H
