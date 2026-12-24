# ArduinoEtherCATSlave

**English** | [简体中文](README.zh-CN.md)

EtherCAT slave library for Arduino: one chip independent object,
`ArduinoEtherCATSlave`, combines the controller front-end, the **Beckhoff SSC
5.11 protocol stack** and the chip HAL drivers (`HAL/<chip>_HAL`).  Bundled
drivers: **ASIX AX58100** (SPI PDI) and **Microchip LAN9252** (SPI).

## Layering

```
AX58100_HAL ax58100;            // chip driver (constructed first)
ArduinoEtherCATSlave esc(ax58100);     // what the application uses
        │  forwards every call
        ▼
ArduinoEtherCAT_HAL               // abstract interface (pure virtual)
        ▲
AX58100_HAL      // chip driver: AX58100 over SPI (src/HAL/AX58100_HAL.*)
LAN9252_HAL      // chip driver: LAN9252 over SPI (src/HAL/LAN9252_HAL.*)
```

- **`ArduinoEtherCATSlave`** – the object the application uses.  It takes an
  `ArduinoEtherCAT_HAL&` in its constructor, forwards the controller calls to
  it, and provides the SSC lifecycle: `begin()` (HAL probe + `MainInit()`),
  `tick()` (`ECAT_CheckTimer()` + `MainLoop()`), `isr()` (`PDI_Isr()`),
  `state()` and the AL state-change callback.  Code above this line never
  names a chip.
- **`ArduinoEtherCAT_HAL`** – the interface a chip driver implements:
  register / DPRAM access, AL state and events, DC time, SII EEPROM handshake,
  diagnostics.  ETG.1000 constants (`ST_*`, `EV_*`, `REG_*`) live here.
- **`AX58100_HAL`** – AX58100 SPI PDI driver.
- **`LAN9252_HAL`** – Microchip LAN9252 SPI driver (indirect ESC CSR + PRAM FIFO access).

## Install

Copy the `ArduinoEtherCATSlave` folder into your sketchbook's `libraries`
directory (or install the zip through the Library Manager).

## Minimal usage

`AX58100_HAL` can be configured in three ways.  In every case declare the HAL
object first, then wrap it in `ArduinoEtherCATSlave` — that is the object the
application uses.

```cpp
#include <ArduinoEtherCATSlave.h>
#include <HAL/AX58100_HAL.h>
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

AX58100_HAL ax58100{makeConfig()};     // 1) the HAL object first ...
ArduinoEtherCATSlave esc(ax58100);         // 2) ... then the EtherCAT object
```

### 2. Pin list

```cpp
// bus, SCK, MOSI, MISO, CS,
//      [IRQ, SYNC0, SYNC1, RSTn, EEP_DONE] = -1, [clockHz] = 4000000
AX58100_HAL ax58100(&SPI, 5, 21, 20, 22, 7, 10, 9, 4, 13, 4000000);
ArduinoEtherCATSlave esc(ax58100);
```

### 3. Default construct, configure before `begin()`

```cpp
AX58100_HAL ax58100;            // no wiring yet
ArduinoEtherCATSlave esc(ax58100);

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

`esc.begin()` probes the AX58100 (SPI mode auto-detect) and then runs the SSC
`MainInit()`.  Call `esc.tick()` from `loop()` — it services the SSC timer,
notifies state changes and runs `MainLoop()`; `esc.isr()` is the optional
interrupt entry (`PDI_Isr()`).

The library ships the Beckhoff SSC 5.11 stack (`src/ssc/`), the CiA402
application hooks (`src/bldc_app.c`) and the glue (`src/ArduinoEtherCATSlave.cpp`:
SSC lifecycle + the `HW_*` hardware layer).  Your sketch only deals with the
`esc` object.

## Adding another chip

Write a class deriving from `ArduinoEtherCAT_HAL` and implement the pure
virtual methods.  Then in the sketch replace the two lines that construct the
HAL:

```cpp
LAN9252_HAL lan9252{...};   // see the bundled LAN9252 driver
ArduinoEtherCATSlave esc(lan9252);
```

Nothing else changes.

## API overview

| Group | Methods |
| --- | --- |
| lifecycle | `begin()`, `isReady()`, `hardReset()`, `holdReset()`, `resetAvailable()` |
| SSC stack | `tick()`, `isr()`, `started()`, `state()`, `setStateCallback()` |
| register / DPRAM | `read8/16/32`, `readBlock`, `write8/16/32`, `writeBlock` |
| AL state | `alControl`, `alStatus`, `alStatusCode`, `alState`, `stateName` |
| link | `dlStatus()`, `linkUp(port)` |
| events | `attachEventCallback`, `enableAlEventIrq`, `alEventMask`, `alEvent`, `poll`, `irqCount`… |
| DC | `systemTime()`, `dcStatus()` |
| SII EEPROM | `eepromReady`, `waitEepromReady`, `eepromOfferedToPdi`, `eepromAcquire`/`Release`, `eepromReadWord(s)` |
| diagnostics | `name()`, `printInfo(Stream&)`, `ramTest()` |

`ArduinoEtherCATSlave::active()` returns the current instance (used by the SSC
hardware layer `HW_*` functions in `src/ArduinoEtherCATSlave.cpp`).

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
