# ArduinoEtherCATSlave

EtherCAT slave controller **HAL** for Arduino: a chip independent front-end
(`ArduinoEtherCAT`) plus chip drivers (`HAL/<chip>_HAL`).  Bundled drivers:
**ASIX AX58100** (SPI PDI) and **Microchip LAN9252** (SPI).

## Layering

```
ArduinoEtherCAT esc(ax58100);     // what the application uses
        │  forwards every call
        ▼
ArduinoEtherCAT_HAL               // abstract interface (pure virtual)
        ▲
AX58100_HAL      // chip driver: AX58100 over SPI (src/HAL/AX58100_HAL.*)
LAN9252_HAL      // chip driver: LAN9252 over SPI (src/HAL/LAN9252_HAL.*)
```

- **`ArduinoEtherCAT`** – concrete front-end.  It takes an
  `ArduinoEtherCAT_HAL&` in its constructor and forwards all methods to it.
  Code above this line never names a chip.
- **`ArduinoEtherCAT_HAL`** – the interface a chip driver implements:
  register / DPRAM access, AL state and events, DC time, SII EEPROM handshake,
  diagnostics.  ETG.1000 constants (`ST_*`, `EV_*`, `REG_*`) live here.
- **`AX58100_HAL`** – AX58100 SPI PDI driver.
- **`LAN9252_HAL`** – Microchip LAN9252 SPI driver (indirect ESC CSR + PRAM FIFO access).

## Layout

`
ArduinoEtherCAT/
├── library.properties
├── keywords.txt
├── src/
│   ├── ArduinoEtherCAT.h/.cpp     front-end (ArduinoEtherCAT) + HAL interface
│   └── HAL/
│       ├── AX58100_HAL.h/.cpp     AX58100 SPI PDI implementation
│       └── LAN9252_HAL.h/.cpp     LAN9252 SPI implementation
└── examples/
    ├── AX58100_Basic/
    └── LAN9252_Basic/
`

## Install

Copy the `ArduinoEtherCAT` folder into your sketchbook's `libraries`
directory (or install the zip through the Library Manager).

## Minimal usage

The `AX58100_HAL` can be configured in three ways; pick one and then wrap it
in `ArduinoEtherCAT`:

```cpp
#include <ArduinoEtherCAT.h>
#include <HAL/AX58100_HAL.h>

ArduinoEtherCAT esc(ax58100);      // same in all three cases
```

### 1. Config struct

```cpp
static AX58100_HAL::Config makeConfig() {
  AX58100_HAL::Config c;
  c.spi     = &SPI;
  c.pinSCK  = 5;
  c.pinMOSI = 21;
  c.pinMISO = 20;
  c.pinCS   = 22;
  c.pinIRQ  = 7;       // -1 if not wired
  c.pinRST  = 4;       // -1 if not wired
  c.clockHz = 4000000;
  return c;
}

AX58100_HAL ax58100{makeConfig()};
```

### 2. Pin list

```cpp
// bus, SCK, MOSI, MISO, CS,
//      [IRQ, SYNC0, SYNC1, RSTn, EEP_DONE] = -1, [clockHz] = 4000000
AX58100_HAL ax58100(&SPI, 5, 21, 20, 22, 7, 10, 9, 4, 13, 4000000);
```

### 3. Default construct, configure before `begin()`

```cpp
AX58100_HAL ax58100;            // no wiring yet
ArduinoEtherCAT esc(ax58100);

void setup() {
  ax58100.config(&SPI, 5, 21, 20, 22, 7, 10, 9, 4, 13, 4000000);
  // or ax58100.config(makeConfig());
  Serial.begin(115200);
  if (!esc.begin()) Serial.println("no ESC answer");
}
```

All three end up as an `AX58100_HAL::Config`; the pin-list forms use the order
**SCK, MOSI, MISO, CS, IRQ, SYNC0, SYNC1, RSTn, EEP_DONE, clockHz** with the
optional ones defaulting to -1 (not wired).  Call `config()` before `esc.begin()`.

`esc.begin()` probes the AX58100 (SPI mode auto-detect), then all the generic
methods are available: `read8/16/32`, `writeBlock`, `alStatus()`, `alState()`,
`dlStatus()`, `linkUp(port)`, `systemTime()`, etc.

The layer above (your EtherCAT stack, PDO mapping, state machine) stays on
your side — this library only abstracts the slave controller hardware.

## Adding another chip

Write a class deriving from `ArduinoEtherCAT_HAL` and implement the pure
virtual methods.  Then in the sketch replace the two lines that construct the
HAL:

```cpp
LAN9252_HAL lan9252{...};   // see the bundled LAN9252 driver
ArduinoEtherCAT esc(lan9252);
```

Nothing else changes.

## API overview

| Group | Methods |
| --- | --- |
| lifecycle | `begin()`, `isReady()`, `hardReset()`, `holdReset()`, `resetAvailable()` |
| register / DPRAM | `read8/16/32`, `readBlock`, `write8/16/32`, `writeBlock` |
| AL state | `alControl`, `alStatus`, `alStatusCode`, `alState`, `stateName` |
| link | `dlStatus()`, `linkUp(port)` |
| events | `attachEventCallback`, `enableAlEventIrq`, `alEventMask`, `alEvent`, `poll`, `irqCount`… |
| DC | `systemTime()`, `dcStatus()` |
| SII EEPROM | `eepromReady`, `waitEepromReady`, `eepromOfferedToPdi`, `eepromAcquire`/`Release`, `eepromReadWord(s)` |
| diagnostics | `name()`, `printInfo(Stream&)`, `ramTest()` |

`ArduinoEtherCAT::active()` returns the front-end instance (used by C-only
SSC hardware layers through the project's `escbr_*` bridge).

## LAN9252_HAL notes

- SPI **mode 0**; READ opcode 0x03 is limited to 30 MHz (default clock 4 MHz).
- The LAN9252 does not map ESC registers / DPRAM directly: `read8/16/32` and
  `write...` go through the ECAT CSR interface (0x300/0x304) for the ESC core
  CSRs and through the PRAM FIFOs (0x308..0x314, 0x000/0x020) for process RAM
  (0x1000..0x1FFF, 4 kB).
- `begin()` polls BYTE_TEST (0x064 == 0x87654321) then HW_CFG.READY (bit 27).
- There is no EEP_DONE pin, so `eepromDoneLevel()` returns -1; use
  `eepromReady()` (ESC CSR 0x0502 bit 12).
- The IRQ pin can be attached like on the AX58100 (`attachInterrupt` on
  CHANGE), but the LAN9252's own interrupt enable (INT_EN) is not configured
  by this driver - the SSC only uses the AL event mask in FreeRun.
- **Not hardware-tested yet** (no LAN9252 board on hand).  The register
  sequences follow the LAN9252 datasheet (DS00001909, ch. 10/12) and the
  SOES LAN9252 reference driver.

## Notes

- The AX58100 driver uses SPI mode 3 and supports the 2-byte addressing
  window 0x0000–0x1FFF (ESC registers + first 4 kB of DPRAM).  The 3-byte
  addressing mode for 0x2000–0x3FFF is not implemented.
- The driver was developed and tested on an ESP32-PICO-V3 with an AX58100.
