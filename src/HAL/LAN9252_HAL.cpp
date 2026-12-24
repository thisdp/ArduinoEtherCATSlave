/*
 * LAN9252_HAL.cpp - Microchip LAN9252 EtherCAT Slave Controller HAL (SPI PDI)
 *
 * Register access is indirect: ESC core CSRs go through ECAT_CSR_CMD/DATA,
 * process RAM through the PRAM FIFOs.  See LAN9252_HAL.h for the details and
 * the datasheet (DS00001909, ch. 10 & 12.11..12.14).
 */
#include "LAN9252_HAL.h"

LAN9252_HAL *LAN9252_HAL::_instance = nullptr;

/* ---------------- directly addressable system CSRs ---------------- */
static const uint16_t REG_SYS_BYTE_TEST     = 0x0064;
static const uint16_t REG_SYS_HW_CFG        = 0x0074;
static const uint16_t REG_SYS_ID_REV        = 0x0050;

static const uint16_t REG_ECAT_CSR_DATA     = 0x0300;
static const uint16_t REG_ECAT_CSR_CMD      = 0x0304;
static const uint16_t REG_PRAM_RD_ADDR_LEN  = 0x0308;
static const uint16_t REG_PRAM_RD_CMD       = 0x030C;
static const uint16_t REG_PRAM_WR_ADDR_LEN  = 0x0310;
static const uint16_t REG_PRAM_WR_CMD       = 0x0314;
static const uint16_t REG_PRAM_RD_FIFO      = 0x0000;
static const uint16_t REG_PRAM_WR_FIFO      = 0x0020;

static const uint32_t kByteTestValue = 0x87654321u;
static const uint32_t kHwCfgReady    = 0x08000000u;   // HW_CFG bit 27
static const uint32_t kCmdBusy       = 0x80000000u;   // CSR_BUSY / PRAM busy
static const uint32_t kCmdAbort      = 0x40000000u;   // PRAM abort
static const uint32_t kCsrRead       = 0x40000000u;   // R_nW bit
static const uint32_t kPramAvail     = 0x00000001u;   // PRAM read/write avail

static const uint32_t kCsrTimeoutUs  = 20000;
static const uint32_t kPramTimeoutUs = 20000;

/* ===================================================================== */
/*  construction                                                         */
/* ===================================================================== */

static LAN9252_HAL::Config pinConfig(SPIClass *bus, int8_t sck, int8_t mosi,
                                     int8_t miso, int8_t cs, int8_t irq,
                                     int8_t sync0, int8_t sync1, int8_t rst,
                                     uint32_t clockHz) {
  LAN9252_HAL::Config c;
  c.spi = bus;
  c.pinSCK = sck;
  c.pinMOSI = mosi;
  c.pinMISO = miso;
  c.pinCS = cs;
  c.pinIRQ = irq;
  c.pinSYNC0 = sync0;
  c.pinSYNC1 = sync1;
  c.pinRST = rst;
  c.clockHz = clockHz;
  return c;
}

LAN9252_HAL::LAN9252_HAL()
    : _spi(nullptr),
      _cfg(),
      _clockHz(4000000),
      _ready(false),
      _eventCb(nullptr),
      _eventCtx(nullptr),
      _irqFlag(false),
      _irqCount(0),
      _sync0Count(0),
      _sync1Count(0) {}

LAN9252_HAL::LAN9252_HAL(const Config &cfg) : LAN9252_HAL() { _cfg = cfg; }

LAN9252_HAL::LAN9252_HAL(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso,
                         int8_t cs, int8_t irq, int8_t sync0, int8_t sync1,
                         int8_t rst, uint32_t clockHz)
    : LAN9252_HAL(pinConfig(bus, sck, mosi, miso, cs, irq, sync0, sync1, rst,
                            clockHz)) {}

void LAN9252_HAL::config(const Config &cfg) { _cfg = cfg; }

void LAN9252_HAL::config(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso,
                         int8_t cs, int8_t irq, int8_t sync0, int8_t sync1,
                         int8_t rst, uint32_t clockHz) {
  _cfg = pinConfig(bus, sck, mosi, miso, cs, irq, sync0, sync1, rst, clockHz);
}

/* ===================================================================== */
/*  SPI transport: directly addressable system CSRs                      */
/* ===================================================================== */

/* READ 0x03: instruction, address MSB/LSB, then data bytes LSB first. */
uint32_t LAN9252_HAL::sysRead32(uint16_t addr) {
  if (_spi == nullptr) return 0;
  _spi->beginTransaction(SPISettings(_clockHz, MSBFIRST, SPI_MODE0));
  digitalWrite(_cfg.pinCS, LOW);
  _spi->transfer(0x03);
  _spi->transfer((uint8_t)(addr >> 8));
  _spi->transfer((uint8_t)(addr & 0xFF));
  uint32_t v = 0;
  for (uint8_t i = 0; i < 4; ++i) {
    v |= (uint32_t)_spi->transfer(0x00) << (8 * i);
  }
  digitalWrite(_cfg.pinCS, HIGH);
  _spi->endTransaction();
  return v;
}

/* WRITE 0x02: instruction, address MSB/LSB, then data bytes LSB first. */
void LAN9252_HAL::sysWrite32(uint16_t addr, uint32_t value) {
  if (_spi == nullptr) return;
  _spi->beginTransaction(SPISettings(_clockHz, MSBFIRST, SPI_MODE0));
  digitalWrite(_cfg.pinCS, LOW);
  _spi->transfer(0x02);
  _spi->transfer((uint8_t)(addr >> 8));
  _spi->transfer((uint8_t)(addr & 0xFF));
  for (uint8_t i = 0; i < 4; ++i) {
    _spi->transfer((uint8_t)(value >> (8 * i)));
  }
  digitalWrite(_cfg.pinCS, HIGH);
  _spi->endTransaction();
}

/* ===================================================================== */
/*  bring-up                                                             */
/* ===================================================================== */

bool LAN9252_HAL::begin() {
  if (_cfg.pinCS < 0) return false;      // configured? (config() / ctor)
  _spi = (_cfg.spi != nullptr) ? _cfg.spi : &SPI;
  _clockHz = (_cfg.clockHz != 0) ? _cfg.clockHz : 4000000;

  pinMode(_cfg.pinCS, OUTPUT);
  digitalWrite(_cfg.pinCS, HIGH);
  if (_cfg.pinIRQ >= 0) pinMode(_cfg.pinIRQ, INPUT);
  if (_cfg.pinSYNC0 >= 0) pinMode(_cfg.pinSYNC0, INPUT);
  if (_cfg.pinSYNC1 >= 0) pinMode(_cfg.pinSYNC1, INPUT);
  if (_cfg.pinRST >= 0) {
    pinMode(_cfg.pinRST, OUTPUT);
    digitalWrite(_cfg.pinRST, HIGH);     // released, chip runs
  }
  _spi->begin(_cfg.pinSCK, _cfg.pinMISO, _cfg.pinMOSI, -1);

  _ready = false;
  _instance = this;

  /* 1) BYTE_TEST returns 0x87654321 when the SPI interface answers */
  bool spiOk = false;
  uint32_t t0 = millis();
  do {
    if (sysRead32(REG_SYS_BYTE_TEST) == kByteTestValue) {
      spiOk = true;
      break;
    }
    delay(1);
  } while ((uint32_t)(millis() - t0) < 500);
  if (!spiOk) return false;

  /* 2) wait for the READY bit (HW_CFG bit 27) - the chip is fully configured */
  bool ready = false;
  t0 = millis();
  do {
    if ((sysRead32(REG_SYS_HW_CFG) & kHwCfgReady) != 0) {
      ready = true;
      break;
    }
    delay(1);
  } while ((uint32_t)(millis() - t0) < 2000);
  if (!ready) return false;

  _ready = true;

  if (_cfg.pinIRQ >= 0) {
    attachInterrupt(digitalPinToInterrupt(_cfg.pinIRQ), irqThunk, CHANGE);
  }
  if (_cfg.pinSYNC0 >= 0) {
    attachInterrupt(digitalPinToInterrupt(_cfg.pinSYNC0), sync0Thunk, RISING);
  }
  if (_cfg.pinSYNC1 >= 0) {
    attachInterrupt(digitalPinToInterrupt(_cfg.pinSYNC1), sync1Thunk, RISING);
  }
  return true;
}

void LAN9252_HAL::hardReset(uint16_t lowUs) {
  if (_cfg.pinRST < 0) return;
  pinMode(_cfg.pinRST, OUTPUT);
  digitalWrite(_cfg.pinRST, HIGH);
  delayMicroseconds(10);
  digitalWrite(_cfg.pinRST, LOW);
  delayMicroseconds(lowUs);
  digitalWrite(_cfg.pinRST, HIGH);
  _irqFlag = false;
  delay(2);
}

bool LAN9252_HAL::holdReset(bool assertReset) {
  if (_cfg.pinRST < 0) return false;
  pinMode(_cfg.pinRST, OUTPUT);
  digitalWrite(_cfg.pinRST, assertReset ? LOW : HIGH);
  return true;
}

/* ===================================================================== */
/*  EtherCAT CSR interface (indirect ESC register access)                */
/* ===================================================================== */

/* ECAT_CSR_CMD: [31] busy/start, [30] R_nW, [18:16] size (1,2,4), [15:0] addr.
 * Size 2 needs a 2-byte aligned address, size 4 a 4-byte aligned one. */
bool LAN9252_HAL::escCsrRead(uint16_t addr, uint8_t size, uint32_t *out) {
  if (!_ready) return false;
  sysWrite32(REG_ECAT_CSR_CMD,
             kCmdBusy | kCsrRead | ((uint32_t)(size & 0x07) << 16) | addr);
  uint32_t t0 = micros();
  for (;;) {
    if ((sysRead32(REG_ECAT_CSR_CMD) & kCmdBusy) == 0) break;
    if ((uint32_t)(micros() - t0) > kCsrTimeoutUs) return false;
  }
  *out = sysRead32(REG_ECAT_CSR_DATA);
  return true;
}

bool LAN9252_HAL::escCsrWrite(uint16_t addr, uint8_t size, uint32_t value) {
  if (!_ready) return false;
  sysWrite32(REG_ECAT_CSR_DATA, value);
  sysWrite32(REG_ECAT_CSR_CMD,
             kCmdBusy | ((uint32_t)(size & 0x07) << 16) | addr);
  uint32_t t0 = micros();
  for (;;) {
    if ((sysRead32(REG_ECAT_CSR_CMD) & kCmdBusy) == 0) break;
    if ((uint32_t)(micros() - t0) > kCsrTimeoutUs) return false;
  }
  return true;
}

/* ===================================================================== */
/*  process RAM FIFOs (4 kB, 0x1000..0x1FFF)                             */
/* ===================================================================== */

bool LAN9252_HAL::pramRead(uint16_t addr, uint8_t *dst, uint16_t len) {
  if (!_ready) return false;
  if (len == 0) return true;
  if (addr < REG_DPRAM || (uint32_t)addr + len > 0x2000) return false;

  sysWrite32(REG_PRAM_RD_ADDR_LEN, ((uint32_t)len << 16) | addr);
  sysWrite32(REG_PRAM_RD_CMD, kCmdBusy);       // start read

  const uint16_t off = addr & 3;               // byte offset of the first dword
  const uint16_t dwords = (uint16_t)((off + len + 3) >> 2);
  uint32_t t0 = micros();
  bool ok = true;

  for (uint16_t i = 0; i < dwords; ++i) {
    for (;;) {
      if ((sysRead32(REG_PRAM_RD_CMD) & kPramAvail) != 0) break;
      if ((uint32_t)(micros() - t0) > kPramTimeoutUs) {
        ok = false;
        break;
      }
    }
    if (!ok) break;

    uint32_t d = sysRead32(REG_PRAM_RD_FIFO);  // FIFO read advances the engine
    for (uint8_t b = 0; b < 4; ++b) {
      uint32_t pos = (uint32_t)i * 4 + b;
      if (pos >= off && pos < (uint32_t)off + len) {
        dst[pos - off] = (uint8_t)(d >> (8 * b));
      }
    }
  }

  if (!ok) {
    sysWrite32(REG_PRAM_RD_CMD, kCmdAbort);
    return false;
  }
  return true;
}

bool LAN9252_HAL::pramWrite(uint16_t addr, const uint8_t *src, uint16_t len) {
  if (!_ready) return false;
  if (len == 0) return true;
  if (addr < REG_DPRAM || (uint32_t)addr + len > 0x2000) return false;

  sysWrite32(REG_PRAM_WR_ADDR_LEN, ((uint32_t)len << 16) | addr);
  sysWrite32(REG_PRAM_WR_CMD, kCmdBusy);       // start write

  const uint16_t off = addr & 3;
  const uint16_t dwords = (uint16_t)((off + len + 3) >> 2);
  uint32_t t0 = micros();
  bool ok = true;

  for (uint16_t i = 0; i < dwords; ++i) {
    for (;;) {
      if ((sysRead32(REG_PRAM_WR_CMD) & kPramAvail) != 0) break;
      if ((uint32_t)(micros() - t0) > kPramTimeoutUs) {
        ok = false;
        break;
      }
    }
    if (!ok) break;

    uint32_t d = 0;
    for (uint8_t b = 0; b < 4; ++b) {
      uint32_t pos = (uint32_t)i * 4 + b;
      if (pos >= off && pos < (uint32_t)off + len) {
        d |= (uint32_t)src[pos - off] << (8 * b);
      }
    }
    sysWrite32(REG_PRAM_WR_FIFO, d);
  }

  if (!ok) {
    sysWrite32(REG_PRAM_WR_CMD, kCmdAbort);
    return false;
  }
  return true;
}

/* ===================================================================== */
/*  register / DPRAM access (ESC address space 0x0000..0x1FFF)           */
/* ===================================================================== */

static inline uint32_t bytesToU32(const uint8_t *p, uint8_t n) {
  uint32_t v = 0;
  for (uint8_t i = 0; i < n; ++i) v |= (uint32_t)p[i] << (8 * i);
  return v;
}

uint8_t LAN9252_HAL::read8(uint16_t addr) {
  if (addr >= REG_DPRAM) {
    uint8_t b = 0;
    if (pramRead(addr, &b, 1)) return b;
    return 0;
  }
  uint32_t v = 0;
  if (!escCsrRead(addr, 1, &v)) return 0;
  return (uint8_t)v;
}

uint16_t LAN9252_HAL::read16(uint16_t addr) {
  if (addr >= REG_DPRAM) {
    uint8_t b[2] = {0, 0};
    if (!pramRead(addr, b, 2)) return 0;
    return (uint16_t)(b[0] | ((uint16_t)b[1] << 8));
  }
  if (addr & 1) {  // size 2 needs a 2-byte aligned address
    return (uint16_t)read8(addr) | ((uint16_t)read8((uint16_t)(addr + 1)) << 8);
  }
  uint32_t v = 0;
  if (!escCsrRead(addr, 2, &v)) return 0;
  return (uint16_t)v;
}

uint32_t LAN9252_HAL::read32(uint16_t addr) {
  if (addr >= REG_DPRAM) {
    uint8_t b[4] = {0, 0, 0, 0};
    if (!pramRead(addr, b, 4)) return 0;
    return bytesToU32(b, 4);
  }
  if (addr & 3) {  // size 4 needs a 4-byte aligned address
    return (uint32_t)read16(addr) | ((uint32_t)read16((uint16_t)(addr + 2)) << 16);
  }
  uint32_t v = 0;
  if (!escCsrRead(addr, 4, &v)) return 0;
  return v;
}

void LAN9252_HAL::readBlock(uint16_t addr, void *dst, uint16_t len) {
  uint8_t *out = (uint8_t *)dst;
  while (len > 0) {
    if (addr >= REG_DPRAM) {
      uint16_t n = len;
      if ((uint32_t)addr + n > 0x2000) n = (uint16_t)(0x2000 - addr);
      if (n == 0) break;
      pramRead(addr, out, n);
      addr = (uint16_t)(addr + n);
      out += n;
      len = (uint16_t)(len - n);
    } else {
      uint16_t n = len;
      if ((uint32_t)addr + n > REG_DPRAM) n = (uint16_t)(REG_DPRAM - addr);
      uint16_t done = 0;
      while (done < n) {
        uint16_t a = (uint16_t)(addr + done);
        uint8_t size;
        if ((a & 3) == 0 && (n - done) >= 4) size = 4;
        else if ((a & 1) == 0 && (n - done) >= 2) size = 2;
        else size = 1;
        uint32_t v = 0;
        if (!escCsrRead(a, size, &v)) return;
        for (uint8_t i = 0; i < size; ++i) out[done + i] = (uint8_t)(v >> (8 * i));
        done = (uint16_t)(done + size);
      }
      addr = (uint16_t)(addr + n);
      out += n;
      len = (uint16_t)(len - n);
    }
  }
}

void LAN9252_HAL::write8(uint16_t addr, uint8_t value) {
  if (addr >= REG_DPRAM) {
    pramWrite(addr, &value, 1);
    return;
  }
  escCsrWrite(addr, 1, value);
}

void LAN9252_HAL::write16(uint16_t addr, uint16_t value) {
  if (addr >= REG_DPRAM) {
    uint8_t b[2] = {(uint8_t)(value & 0xFF), (uint8_t)(value >> 8)};
    pramWrite(addr, b, 2);
    return;
  }
  if (addr & 1) {
    write8(addr, (uint8_t)value);
    write8((uint16_t)(addr + 1), (uint8_t)(value >> 8));
    return;
  }
  escCsrWrite(addr, 2, value);
}

void LAN9252_HAL::write32(uint16_t addr, uint32_t value) {
  if (addr >= REG_DPRAM) {
    uint8_t b[4] = {(uint8_t)(value & 0xFF), (uint8_t)((value >> 8) & 0xFF),
                    (uint8_t)((value >> 16) & 0xFF), (uint8_t)(value >> 24)};
    pramWrite(addr, b, 4);
    return;
  }
  if (addr & 3) {
    write16(addr, (uint16_t)value);
    write16((uint16_t)(addr + 2), (uint16_t)(value >> 16));
    return;
  }
  escCsrWrite(addr, 4, value);
}

void LAN9252_HAL::writeBlock(uint16_t addr, const void *src, uint16_t len) {
  const uint8_t *in = (const uint8_t *)src;
  while (len > 0) {
    if (addr >= REG_DPRAM) {
      uint16_t n = len;
      if ((uint32_t)addr + n > 0x2000) n = (uint16_t)(0x2000 - addr);
      if (n == 0) break;
      pramWrite(addr, in, n);
      addr = (uint16_t)(addr + n);
      in += n;
      len = (uint16_t)(len - n);
    } else {
      uint16_t n = len;
      if ((uint32_t)addr + n > REG_DPRAM) n = (uint16_t)(REG_DPRAM - addr);
      uint16_t done = 0;
      while (done < n) {
        uint16_t a = (uint16_t)(addr + done);
        uint8_t size;
        if ((a & 3) == 0 && (n - done) >= 4) size = 4;
        else if ((a & 1) == 0 && (n - done) >= 2) size = 2;
        else size = 1;
        escCsrWrite(a, size, bytesToU32(in + done, size));
        done = (uint16_t)(done + size);
      }
      addr = (uint16_t)(addr + n);
      in += n;
      len = (uint16_t)(len - n);
    }
  }
}

/* ===================================================================== */
/*  link / interrupts / DC                                                */
/* ===================================================================== */

bool LAN9252_HAL::linkUp(uint8_t port) {
  if (port > 3) return false;
  return (dlStatus() >> (4 + port)) & 0x01;
}

bool LAN9252_HAL::commUp(uint8_t port) {
  if (port > 3) return false;
  return (dlStatus() >> (8 + port)) & 0x01;
}

void IRAM_ATTR LAN9252_HAL::irqThunk() {
  LAN9252_HAL *self = _instance;
  if (self == nullptr) return;
  self->_irqFlag = true;
  self->_irqCount++;
}

void IRAM_ATTR LAN9252_HAL::sync0Thunk() {
  LAN9252_HAL *self = _instance;
  if (self != nullptr) self->_sync0Count++;
}

void IRAM_ATTR LAN9252_HAL::sync1Thunk() {
  LAN9252_HAL *self = _instance;
  if (self != nullptr) self->_sync1Count++;
}

void LAN9252_HAL::attachEventCallback(void (*cb)(uint32_t event, void *ctx),
                                      void *ctx) {
  _eventCb = cb;
  _eventCtx = ctx;
}

void LAN9252_HAL::enableAlEventIrq(uint32_t mask) {
  write32(REG_AL_EVENT_MASK, mask);
}

void LAN9252_HAL::disableAlEventIrq() { write32(REG_AL_EVENT_MASK, 0); }

/* GPIO ISR only sets a flag; call poll() from loop() to service the event. */
void LAN9252_HAL::poll() {
  if (!_irqFlag) return;
  _irqFlag = false;
  uint32_t ev = alEvent();
  if (ev == 0) return;
  if (_eventCb != nullptr) _eventCb(ev, _eventCtx);
}

uint64_t LAN9252_HAL::systemTime() {
  uint8_t b[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  readBlock(0x0910, b, 8);
  uint64_t t = 0;
  for (int i = 7; i >= 0; --i) t = (t << 8) | b[i];
  return t;
}

/* ===================================================================== */
/*  SII EEPROM (ESC CSR 0x0500..0x050F)                                  */
/* ===================================================================== */

bool LAN9252_HAL::eepromReady() {
  if (!_ready) return false;
  return (read16(REG_EEPROM_CTRL) & 0x1000) == 0;  // bit12 = not loaded
}

bool LAN9252_HAL::waitEepromReady(uint32_t timeoutMs) {
  uint32_t t0 = millis();
  do {
    if (eepromReady()) return true;
    delay(1);
  } while ((uint32_t)(millis() - t0) < timeoutMs);
  return false;
}

bool LAN9252_HAL::eepromOfferedToPdi() {
  if (!_ready) return false;
  return (read8(REG_EEPROM_CFG) & 0x01) != 0;
}

bool LAN9252_HAL::eepromAcquire() {
  if (!_ready) return false;
  if (!eepromOfferedToPdi()) return false;
  write8(REG_EEPROM_CFG + 1, 0x01);
  return (read8(REG_EEPROM_CFG + 1) & 0x01) != 0;
}

void LAN9252_HAL::eepromRelease() {
  if (!_ready) return;
  write8(REG_EEPROM_CFG + 1, 0x00);
}

uint16_t LAN9252_HAL::eepromReadWord(uint16_t wordAddr) {
  if (!_ready) return 0xFFFF;
  write32(REG_EEPROM_ADDR, wordAddr);
  write16(REG_EEPROM_CTRL, 0x0100);        // read command
  uint32_t t0 = micros();
  while (read16(REG_EEPROM_CTRL) & 0x8000) {
    if ((uint32_t)(micros() - t0) > 5000) return 0xFFFF;
  }
  return (uint16_t)(read32(REG_EEPROM_DATA) & 0xFFFF);
}

bool LAN9252_HAL::eepromReadWords(uint16_t wordAddr, uint16_t *dst,
                                  uint16_t count) {
  if (!_ready || dst == nullptr) return false;
  for (uint16_t i = 0; i < count; ++i) {
    dst[i] = eepromReadWord((uint16_t)(wordAddr + i));
  }
  return true;
}

/* ===================================================================== */
/*  diagnostics                                                           */
/* ===================================================================== */

void LAN9252_HAL::printInfo(Stream &out) {
  char line[128];
  uint16_t dl = dlStatus();
  uint16_t st = alStatus();

  out.println(F("--- LAN9252 ---"));
  snprintf(line, sizeof(line), "  SPI            : mode 0, %lu Hz\r\n",
           (unsigned long)_clockHz);
  out.print(line);
  snprintf(line, sizeof(line), "  ID_REV         : 0x%08lX\r\n",
           (unsigned long)sysRead32(REG_SYS_ID_REV));
  out.print(line);
  snprintf(line, sizeof(line), "  ESC type/rev   : 0x%02X / 0x%02X   build 0x%04X\r\n",
           type(), revision(), build());
  out.print(line);
  snprintf(line, sizeof(line), "  FMMU / SM      : %u / %u\r\n", fmmuCount(), smCount());
  out.print(line);
  snprintf(line, sizeof(line), "  DPRAM          : %u kB, port descriptor 0x%02X, features 0x%04X\r\n",
           ramSizeKb(), portDescriptor(), features());
  out.print(line);
  snprintf(line, sizeof(line), "  PDI control    : 0x%02X %s\r\n", pdiControl(),
           pdiControl() == 0x05 ? "(SPI slave)" : "(!! expected 0x05)");
  out.print(line);
  snprintf(line, sizeof(line), "  AL state       : %s (0x%02X), status code 0x%04X\r\n",
           stateName((uint8_t)(st & 0x0F)), st & 0x0F, alStatusCode());
  out.print(line);
  snprintf(line, sizeof(line), "  DL status      : 0x%04X  link p0/p1/p2 = %d/%d/%d  comm = %d/%d/%d\r\n",
           dl, linkUp(0), linkUp(1), linkUp(2), commUp(0), commUp(1), commUp(2));
  out.print(line);
}

/* Byte-pattern test in the 4 kB process RAM; only while the ESC is in INIT. */
bool LAN9252_HAL::ramTest(uint16_t addr, uint16_t len, Stream *out) {
  if (!_ready) return false;
  if (alState() != ST_INIT) {
    if (out) out->println(F("  RAM test skipped: ESC is not in INIT"));
    return false;
  }
  if (addr < REG_DPRAM) addr = REG_DPRAM;

  const uint16_t kChunk = 32;
  uint8_t tx[kChunk];
  uint8_t rx[kChunk];
  bool ok = true;
  uint16_t done = 0;

  while (done < len && ok) {
    uint16_t n = (uint16_t)((len - done) > kChunk ? kChunk : (len - done));
    for (uint16_t i = 0; i < n; ++i) tx[i] = (uint8_t)((done + i) ^ 0x5A);
    writeBlock((uint16_t)(addr + done), tx, n);
    readBlock((uint16_t)(addr + done), rx, n);
    for (uint16_t i = 0; i < n; ++i) {
      if (tx[i] != rx[i]) {
        ok = false;
        if (out) {
          char line[96];
          snprintf(line, sizeof(line),
                   "  RAM mismatch @0x%04X: wrote 0x%02X read 0x%02X\r\n",
                   addr + done + i, tx[i], rx[i]);
          out->print(line);
        }
        break;
      }
    }
    done = (uint16_t)(done + n);
  }

  if (out) {
    char line[96];
    snprintf(line, sizeof(line), "  RAM test 0x%04X..0x%04X : %s\r\n", addr,
             addr + len - 1, ok ? "PASS" : "FAIL");
    out->print(line);
  }
  return ok;
}
