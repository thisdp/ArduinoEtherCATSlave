/*
 * AX58100_HAL.cpp - ASIX AX58100 EtherCAT Slave Controller HAL (SPI PDI)
 *
 * See AX58100_HAL.h for the SPI protocol description.
 */
#include "AX58100_HAL.h"

AX58100_HAL *AX58100_HAL::_instance = nullptr;

/* ===================================================================== */
/*  construction / bring-up                                              */
/* ===================================================================== */

AX58100_HAL::AX58100_HAL()
    : _spi(nullptr),
      _settings(),
      _cfg(),
      _clockHz(4000000),
      _spiMode(SPI_MODE3),
      _ready(false),
      _eepromShift(0),
      _eventCb(nullptr),
      _eventCtx(nullptr),
      _irqFlag(false),
      _irqCount(0),
      _sync0Count(0),
      _sync1Count(0) {}

AX58100_HAL::AX58100_HAL(const Config &cfg) : AX58100_HAL() { _cfg = cfg; }

/* Build a Config from a pin list (shared by the ctor / config() / begin()).
 * Order: SCK, MOSI, MISO, CS, then optional IRQ, SYNC0, SYNC1, RSTn,
 * EEP_DONE and the SPI clock.  -1 = not wired. */
static AX58100_HAL::Config pinConfig(SPIClass *bus, int8_t sck, int8_t mosi,
                                     int8_t miso, int8_t cs, int8_t irq,
                                     int8_t sync0, int8_t sync1, int8_t rst,
                                     int8_t eepDone, uint32_t clockHz) {
  AX58100_HAL::Config c;
  c.spi = bus;
  c.pinSCK = sck;
  c.pinMOSI = mosi;
  c.pinMISO = miso;
  c.pinCS = cs;
  c.pinIRQ = irq;
  c.pinSYNC0 = sync0;
  c.pinSYNC1 = sync1;
  c.pinRST = rst;
  c.pinEEP_DONE = eepDone;
  c.clockHz = clockHz;
  return c;
}

AX58100_HAL::AX58100_HAL(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso,
                         int8_t cs, int8_t irq, int8_t sync0, int8_t sync1,
                         int8_t rst, int8_t eepDone, uint32_t clockHz)
    : AX58100_HAL(pinConfig(bus, sck, mosi, miso, cs, irq, sync0, sync1, rst,
                            eepDone, clockHz)) {}

void AX58100_HAL::config(const Config &cfg) { _cfg = cfg; }

void AX58100_HAL::config(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso,
                         int8_t cs, int8_t irq, int8_t sync0, int8_t sync1,
                         int8_t rst, int8_t eepDone, uint32_t clockHz) {
  _cfg = pinConfig(bus, sck, mosi, miso, cs, irq, sync0, sync1, rst, eepDone,
                   clockHz);
}

/* No-argument HAL entry: probe with the wiring stored in _cfg. */
bool AX58100_HAL::begin() { return begin(_cfg); }

bool AX58100_HAL::begin(SPIClass *bus, int8_t sck, int8_t mosi, int8_t miso,
                        int8_t cs, int8_t irq, int8_t sync0, int8_t sync1,
                        int8_t rst, int8_t eepDone, uint32_t clockHz) {
  return begin(pinConfig(bus, sck, mosi, miso, cs, irq, sync0, sync1, rst,
                         eepDone, clockHz));
}

bool AX58100_HAL::begin(const Config &cfg, uint32_t probeTimeoutMs) {
  _cfg = cfg;
  if (_cfg.pinCS < 0) {          /* no config() call / incomplete wiring */
    _ready = false;
    return false;
  }
  if (_cfg.spi == nullptr) _cfg.spi = &SPI;
  _spi = _cfg.spi;
  _clockHz = (_cfg.clockHz != 0) ? _cfg.clockHz : 4000000;

  if (_cfg.pinCS >= 0) {
    pinMode(_cfg.pinCS, OUTPUT);
    digitalWrite(_cfg.pinCS, HIGH);
  }
  if (_cfg.pinIRQ >= 0) pinMode(_cfg.pinIRQ, INPUT);
  if (_cfg.pinSYNC0 >= 0) pinMode(_cfg.pinSYNC0, INPUT);
  if (_cfg.pinSYNC1 >= 0) pinMode(_cfg.pinSYNC1, INPUT);
  if (_cfg.pinRST >= 0) {
    pinMode(_cfg.pinRST, OUTPUT);
    digitalWrite(_cfg.pinRST, HIGH);  // released, ESC runs
  }
  if (_cfg.pinEEP_DONE >= 0) pinMode(_cfg.pinEEP_DONE, INPUT);

  _spi->begin(_cfg.pinSCK, _cfg.pinMISO, _cfg.pinMOSI, -1);
  _instance = this;

  /* The SPI mode is fixed by the "SPI mode" field of the EEPROM PDI
   * configuration (byte 0x02, bits 1:0). Since we cannot know how the EEPROM
   * of a given board was programmed, all four modes are tried. */
  static const uint8_t kModes[] = {SPI_MODE3, SPI_MODE0, SPI_MODE1, SPI_MODE2};
  _ready = false;
  for (uint8_t i = 0; i < sizeof(kModes); ++i) {
    _spiMode = kModes[i];
    _settings = SPISettings(_clockHz, MSBFIRST, _spiMode);
    if (probe(probeTimeoutMs / 4)) {
      _ready = true;
      break;
    }
  }
  if (!_ready) return false;

  /* ---- interrupt sources (SINT, SYNC0, SYNC1 are ESC outputs) ---- */
  if (_cfg.pinIRQ >= 0) {
    attachInterrupt(digitalPinToInterrupt(_cfg.pinIRQ), irqThunk, CHANGE);
  }
  if (_cfg.pinSYNC0 >= 0) {
    attachInterrupt(digitalPinToInterrupt(_cfg.pinSYNC0), sync0Thunk, RISING);
  }
  if (_cfg.pinSYNC1 >= 0) {
    attachInterrupt(digitalPinToInterrupt(_cfg.pinSYNC1), sync1Thunk, RISING);
  }

  /* The AX58100 EEPROM Address register (0x0504) uses word addresses, same as
   * the ET1100. Keep the shift at 0. */
  _eepromShift = 0;

  return true;
}

bool AX58100_HAL::probe(uint32_t timeoutMs) {
  uint32_t start = millis();
  do {
    if (signatureOk()) return true;
    delay(5);
  } while ((uint32_t)(millis() - start) < timeoutMs);
  return false;
}

/* A responding ESC answers with a sane type / FMMU / SM count, and the same
 * values on a second read. A floating or idle MISO line reads back as 0x00 or
 * 0xFF for everything, and a wrong SPI mode usually returns unstable data -
 * both are rejected here. */
bool AX58100_HAL::signatureOk() {
  uint8_t t1 = read8(REG_TYPE);
  uint8_t f1 = read8(REG_FMMU_COUNT);
  uint8_t s1 = read8(REG_SM_COUNT);
  uint8_t r1 = read8(REG_RAM_SIZE);

  if (t1 == 0x00 || t1 == 0xFF) return false;
  if (f1 == 0 || f1 > 16) return false;
  if (s1 == 0 || s1 > 16) return false;

  uint8_t t2 = read8(REG_TYPE);
  uint8_t f2 = read8(REG_FMMU_COUNT);
  uint8_t s2 = read8(REG_SM_COUNT);
  uint8_t r2 = read8(REG_RAM_SIZE);

  return (t1 == t2) && (f1 == f2) && (s1 == s2) && (r1 == r2);
}

/* ===================================================================== */
/*  raw SPI frame handling                                               */
/* ===================================================================== */

void AX58100_HAL::sendCommand(uint16_t addr, uint8_t cmd) {
  /* 16 bit command word, MSB first: [15:3] address, [2:0] command */
  uint16_t word = (uint16_t)(((addr & 0x1FFF) << 3) | (cmd & 0x07));
  _spi->transfer((uint8_t)(word >> 8));
  _spi->transfer((uint8_t)(word & 0xFF));
}

void AX58100_HAL::readBlock(uint16_t addr, void *dst, uint16_t len) {
  if (len == 0) return;
  uint8_t *p = static_cast<uint8_t *>(dst);

  _spi->beginTransaction(_settings);
  digitalWrite(_cfg.pinCS, LOW);
  sendCommand(addr, CMD_READ);

  /* Tread: the AX58100 needs >= 240 ns between the last address bit and the
   * first data bit. At <= 4 MHz one SCLK period already covers that; above
   * that a short gap is inserted instead of a dummy byte (a dummy byte would
   * shift the data by one byte). */
  if (_clockHz > 4500000UL) delayMicroseconds(1);

  for (uint16_t i = 0; i < len; ++i) {
    /* MOSI must be high for the last byte: end-of-read marker */
    uint8_t out = (i + 1u == len) ? 0xFF : 0x00;
    p[i] = _spi->transfer(out);
  }
  digitalWrite(_cfg.pinCS, HIGH);
  _spi->endTransaction();
}

void AX58100_HAL::writeBlock(uint16_t addr, const void *src, uint16_t len) {
  if (len == 0) return;
  const uint8_t *p = static_cast<const uint8_t *>(src);

  _spi->beginTransaction(_settings);
  digitalWrite(_cfg.pinCS, LOW);
  sendCommand(addr, CMD_WRITE);
  for (uint16_t i = 0; i < len; ++i) {
    _spi->transfer(p[i]);
  }
  digitalWrite(_cfg.pinCS, HIGH);
  _spi->endTransaction();
}

uint8_t AX58100_HAL::read8(uint16_t addr) {
  uint8_t v = 0xFF;
  readBlock(addr, &v, 1);
  return v;
}

uint16_t AX58100_HAL::read16(uint16_t addr) {
  uint8_t b[2] = {0, 0};
  readBlock(addr, b, 2);
  return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

uint32_t AX58100_HAL::read32(uint16_t addr) {
  uint8_t b[4] = {0, 0, 0, 0};
  readBlock(addr, b, 4);
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) |
         ((uint32_t)b[3] << 24);
}

void AX58100_HAL::write8(uint16_t addr, uint8_t value) { writeBlock(addr, &value, 1); }

void AX58100_HAL::write16(uint16_t addr, uint16_t value) {
  uint8_t b[2] = {(uint8_t)(value & 0xFF), (uint8_t)(value >> 8)};
  writeBlock(addr, b, 2);
}

void AX58100_HAL::write32(uint16_t addr, uint32_t value) {
  uint8_t b[4] = {(uint8_t)(value & 0xFF), (uint8_t)((value >> 8) & 0xFF),
                  (uint8_t)((value >> 16) & 0xFF), (uint8_t)((value >> 24) & 0xFF)};
  writeBlock(addr, b, 4);
}

/* ===================================================================== */
/*  identity / status                                                    */
/* ===================================================================== */

uint8_t  AX58100_HAL::type() { return read8(REG_TYPE); }
uint8_t  AX58100_HAL::revision() { return read8(REG_REVISION); }
uint32_t AX58100_HAL::build() { return read16(REG_BUILD); }
uint16_t AX58100_HAL::features() { return read16(REG_FEATURES); }
uint8_t  AX58100_HAL::fmmuCount() { return read8(REG_FMMU_COUNT); }
uint8_t  AX58100_HAL::smCount() { return read8(REG_SM_COUNT); }
uint8_t  AX58100_HAL::ramSizeKb() { return read8(REG_RAM_SIZE); }
uint8_t  AX58100_HAL::portDescriptor() { return read8(REG_PORT_DESC); }
uint8_t  AX58100_HAL::pdiControl() { return read8(REG_PDI_CONTROL); }
uint8_t  AX58100_HAL::escConfig() { return read8(REG_ESC_CONFIG); }
uint16_t AX58100_HAL::dlStatus() { return read16(REG_DL_STATUS); }
uint16_t AX58100_HAL::alControl() { return read16(REG_AL_CONTROL); }
uint16_t AX58100_HAL::alStatus() { return read16(REG_AL_STATUS); }
uint16_t AX58100_HAL::alStatusCode() { return read16(REG_AL_STATUS_CODE); }
uint8_t  AX58100_HAL::alState() { return (uint8_t)(alStatus() & 0x0F); }
uint16_t AX58100_HAL::dcStatus() { return read16(REG_DC_STATUS); }

/* ESC DL status (0x0110), ET1100 compatible layout:
 *   bit  0      PDI operational
 *   bits 4..7   link status of port 0..3
 *   bits 8..11  communication status of port 0..3 */
bool AX58100_HAL::linkUp(uint8_t port) {
  if (port > 3) return false;
  return (dlStatus() >> (4 + port)) & 0x01;
}

bool AX58100_HAL::commUp(uint8_t port) {
  if (port > 3) return false;
  return (dlStatus() >> (8 + port)) & 0x01;
}


bool AX58100_HAL::requestState(uint8_t state, uint16_t timeoutMs) {
  if (!_ready) return false;
  uint16_t ctrl = alControl();
  ctrl = (uint16_t)((ctrl & 0xFFF0u) | (state & 0x0F));
  write16(REG_AL_CONTROL, ctrl);

  uint32_t start = millis();
  while ((uint32_t)(millis() - start) < timeoutMs) {
    if (alState() == (state & 0x0F)) return true;
    delay(1);
  }
  return false;
}

/* ===================================================================== */
/*  interrupts                                                           */
/* ===================================================================== */

void IRAM_ATTR AX58100_HAL::irqThunk() {
  AX58100_HAL *self = _instance;
  if (self == nullptr) return;
  self->_irqFlag = true;
  self->_irqCount++;
}

void IRAM_ATTR AX58100_HAL::sync0Thunk() {
  AX58100_HAL *self = _instance;
  if (self == nullptr) return;
  self->_sync0Count++;
}

void IRAM_ATTR AX58100_HAL::sync1Thunk() {
  AX58100_HAL *self = _instance;
  if (self == nullptr) return;
  self->_sync1Count++;
}

void AX58100_HAL::attachEventCallback(void (*cb)(uint32_t event, void *ctx), void *ctx) {
  _eventCb = cb;
  _eventCtx = ctx;
}

void AX58100_HAL::enableAlEventIrq(uint32_t mask) { write32(REG_AL_EVENT_MASK, mask); }

void AX58100_HAL::disableAlEventIrq() { write32(REG_AL_EVENT_MASK, 0); }

uint32_t AX58100_HAL::alEventMask() { return read32(REG_AL_EVENT_MASK); }

uint32_t AX58100_HAL::alEvent() { return read32(REG_AL_EVENT); }

uint32_t AX58100_HAL::irqCount() { return _irqCount; }
uint32_t AX58100_HAL::sync0Count() { return _sync0Count; }
uint32_t AX58100_HAL::sync1Count() { return _sync1Count; }

/* The GPIO ISR only sets a flag: SPI transactions must not run inside the ISR
 * (they would collide with the loop() context). Call poll() from loop(). */
void AX58100_HAL::poll() {
  if (!_irqFlag) return;
  _irqFlag = false;

  uint32_t ev = alEvent();       // reading clears the pending event bits
  if (ev == 0) return;           // spurious edge (IRQ already serviced)
  if (_eventCb != nullptr) _eventCb(ev, _eventCtx);
}

/* ===================================================================== */
/*  distributed clocks                                                   */
/* ===================================================================== */

uint64_t AX58100_HAL::systemTime() {
  uint8_t b[8] = {0};
  readBlock(REG_DC_SYSTEM_TIME, b, 8);
  uint64_t t = 0;
  for (int i = 7; i >= 0; --i) t = (t << 8) | b[i];
  return t;
}

/* ===================================================================== */
/*  reset / EEPROM readiness                                             */
/* ===================================================================== */

void AX58100_HAL::hardReset(uint16_t lowUs) {
  if (_cfg.pinRST < 0) return;

  pinMode(_cfg.pinRST, OUTPUT);
  digitalWrite(_cfg.pinRST, HIGH);
  delayMicroseconds(10);
  digitalWrite(_cfg.pinRST, LOW);
  delayMicroseconds(lowUs);   // datasheet: Trst >= 40 us
  digitalWrite(_cfg.pinRST, HIGH);

  _irqFlag = false;
  delay(2);                   // TDelay 65 us, then the EEPROM load starts
}


/* Hold the ESC in reset (RSTn low) while the MCU owns the SII EEPROM bus. */
bool AX58100_HAL::holdReset(bool assertReset) {
  if (_cfg.pinRST < 0) return false;
  pinMode(_cfg.pinRST, OUTPUT);
  digitalWrite(_cfg.pinRST, assertReset ? LOW : HIGH);
  return true;
}

bool AX58100_HAL::resetAvailable() const { return _cfg.pinRST >= 0; }

/* Raw EEP_DONE pin level; -1 when the pin is not wired. */
int8_t AX58100_HAL::eepromDoneLevel() {
  if (_cfg.pinEEP_DONE < 0) return -1;
  return digitalRead(_cfg.pinEEP_DONE);
}

uint16_t AX58100_HAL::eepromStatusWord() {
  if (!_ready) return 0xFFFF;
  return read16(REG_EEPROM_CTRL);
}

bool AX58100_HAL::eepromReady() {
  if (_cfg.pinEEP_DONE >= 0) return digitalRead(_cfg.pinEEP_DONE) == HIGH;
  if (!_ready) return false;
  /* bit 12 = "EEPROM not loaded" - set when the checksum did not match */
  return (read16(REG_EEPROM_CTRL) & 0x1000) == 0;
}

bool AX58100_HAL::waitEepromReady(uint32_t timeoutMs) {
  uint32_t start = millis();
  do {
    if (eepromReady()) return true;
    delay(1);
  } while ((uint32_t)(millis() - start) < timeoutMs);
  return false;
}

/* ===================================================================== */
/*  EEPROM / SII                                                         */
/* ===================================================================== */

/* 0x0500 bit0: EEPROM control is offered to the PDI (written by ECAT). */
bool AX58100_HAL::eepromOfferedToPdi() {
  if (!_ready) return false;
  return (read8(REG_EEPROM_CFG) & 0x01) != 0;
}

/* 0x0501 bit0: PDI takes EEPROM access. Only writable while the ECAT has
 * offered control (0x0500[0]=1) and does not force ECAT access (0x0500[1]=0). */
bool AX58100_HAL::eepromAcquire() {
  if (!_ready) return false;
  if (!eepromOfferedToPdi()) return false;
  write8(REG_EEPROM_CFG + 1, 0x01);
  return (read8(REG_EEPROM_CFG + 1) & 0x01) != 0;
}

void AX58100_HAL::eepromRelease() {
  if (!_ready) return;
  write8(REG_EEPROM_CFG + 1, 0x00);
}

uint32_t AX58100_HAL::eepromReadDWord(uint16_t wordAddr) {
  if (!_ready) return 0xFFFFFFFFu;

  write32(REG_EEPROM_ADDR, (uint32_t)wordAddr << _eepromShift);
  write16(REG_EEPROM_CTRL, 0x0100);  // read command, 4 bytes

  uint32_t start = micros();
  while ((uint32_t)(micros() - start) < 5000) {
    if ((read16(REG_EEPROM_CTRL) & 0x8000) == 0) break;  // busy bit
  }
  return read32(REG_EEPROM_DATA);
}

uint16_t AX58100_HAL::eepromReadWord(uint16_t wordAddr) {
  return (uint16_t)(eepromReadDWord(wordAddr) & 0xFFFFu);
}

uint16_t AX58100_HAL::eepromStatus() { return read16(REG_EEPROM_CTRL); }

bool AX58100_HAL::eepromReadWords(uint16_t wordAddr, uint16_t *dst, uint16_t count) {
  if (!_ready || dst == nullptr) return false;

  for (uint16_t i = 0; i < count; ++i) {
    uint32_t d = eepromReadDWord((uint16_t)(wordAddr + i));
    if (d == 0xFFFFFFFFu) return false;
    dst[i] = (uint16_t)(d & 0xFFFFu);
  }
  return true;
}

uint32_t AX58100_HAL::vendorId() {
  uint32_t lo = eepromReadWord(0x0008);
  uint32_t hi = eepromReadWord(0x0009);
  return lo | (hi << 16);
}

uint32_t AX58100_HAL::productCode() {
  uint32_t lo = eepromReadWord(0x000A);
  uint32_t hi = eepromReadWord(0x000B);
  return lo | (hi << 16);
}

uint32_t AX58100_HAL::deviceRevision() {
  uint32_t lo = eepromReadWord(0x000C);
  uint32_t hi = eepromReadWord(0x000D);
  return lo | (hi << 16);
}

uint32_t AX58100_HAL::serialNumber() {
  uint32_t lo = eepromReadWord(0x000E);
  uint32_t hi = eepromReadWord(0x000F);
  return lo | (hi << 16);
}

bool AX58100_HAL::eepromBlank() {
  uint32_t vid = vendorId();
  return (vid == 0xFFFFFFFFu) || (vid == 0u);
}

/* ===================================================================== */
/*  diagnostics                                                          */
/* ===================================================================== */

void AX58100_HAL::printInfo(Stream &out) {
  char line[128];
  uint16_t dl = dlStatus();
  uint16_t st = alStatus();

  out.println(F("--- AX58100 ---"));
  snprintf(line, sizeof(line), "  SPI            : mode %u, %lu Hz\r\n", _spiMode,
           (unsigned long)_clockHz);
  out.print(line);
  snprintf(line, sizeof(line), "  ESC type/rev   : 0x%02X / 0x%02X   build 0x%08lX\r\n", type(),
           revision(), (unsigned long)build());
  out.print(line);
  snprintf(line, sizeof(line), "  FMMU / SM      : %u / %u\r\n", fmmuCount(), smCount());
  out.print(line);
  snprintf(line, sizeof(line), "  DPRAM          : %u kB, port descriptor 0x%02X, features 0x%04X\r\n",
           ramSizeKb(), portDescriptor(), features());
  out.print(line);
  snprintf(line, sizeof(line), "  PDI control    : 0x%02X %s\r\n", pdiControl(),
           pdiControl() == 0x05 ? "(SPI slave)" : "(!! expected 0x05)");
  out.print(line);
  snprintf(line, sizeof(line), "  ESC config     : 0x%02X\r\n", escConfig());
  out.print(line);
  snprintf(line, sizeof(line), "  AL state       : %s (0x%02X), status code 0x%04X\r\n",
           stateName((uint8_t)(st & 0x0F)), st & 0x0F, alStatusCode());
  out.print(line);
  snprintf(line, sizeof(line), "  DL status      : 0x%04X  link p0/p1/p2 = %d/%d/%d  comm = %d/%d/%d\r\n",
           dl, linkUp(0), linkUp(1), linkUp(2), commUp(0), commUp(1), commUp(2));
  out.print(line);
}

void AX58100_HAL::printEepromInfo(Stream &out) {
  char line[128];
  uint16_t st = eepromStatus();

  out.println(F("--- EEPROM (SII) ---"));
  snprintf(line, sizeof(line), "  control/status : 0x%04X%s\r\n", st,
           (st & 0x8000) ? " (busy)" : "");
  out.print(line);
  snprintf(line, sizeof(line), "  addressing     : %s\r\n", _eepromShift ? "byte" : "word");
  out.print(line);
  snprintf(line, sizeof(line), "  vendor id      : 0x%08lX\r\n", (unsigned long)vendorId());
  out.print(line);
  snprintf(line, sizeof(line), "  product code   : 0x%08lX\r\n", (unsigned long)productCode());
  out.print(line);
  snprintf(line, sizeof(line), "  revision       : 0x%08lX\r\n", (unsigned long)deviceRevision());
  out.print(line);
  snprintf(line, sizeof(line), "  serial         : 0x%08lX\r\n", (unsigned long)serialNumber());
  out.print(line);

  if (eepromBlank()) {
    out.println(F("  !! EEPROM looks blank: the ESC has no valid configuration."));
    out.println(F("     Program the SII (ESI -> EEPROM) before expecting EtherCAT traffic."));
  }
}

/* Writes a byte pattern into the process data RAM and reads it back.
 * Only allowed while the ESC is in INIT (the master must not own the RAM). */
bool AX58100_HAL::ramTest(uint16_t addr, uint16_t len, Stream *out) {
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
    for (uint16_t i = 0; i < n; ++i) {
      tx[i] = (uint8_t)((done + i) ^ 0x5A);
    }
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
