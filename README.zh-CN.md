# ArduinoEtherCATSlave

[English](README.md) | **简体中文**

面向 Arduino 的 EtherCAT 从站控制器 **HAL**（硬件抽象层）：一个与芯片无关的前端
（`ArduinoEtherCAT`）加上若干芯片驱动（`HAL/<chip>_HAL`）。内置两个驱动：
**ASIX AX58100**（SPI PDI）和 **Microchip LAN9252**（SPI）。

## 分层

```
AX58100_HAL ax58100;              // 芯片 HAL 对象（先构造）
ArduinoEtherCAT esc(ax58100);     // 应用使用的对象
        │  所有调用都转发给它
        ▼
ArduinoEtherCAT_HAL               // 抽象接口（纯虚函数）
        ▲
AX58100_HAL      // 芯片驱动：AX58100，SPI 接口（src/HAL/AX58100_HAL.*）
LAN9252_HAL      // 芯片驱动：LAN9252，SPI 接口（src/HAL/LAN9252_HAL.*）
```

- **`ArduinoEtherCAT`** —— 具体的前端类。构造函数接收一个 `ArduinoEtherCAT_HAL&`，
  所有方法都转发给它。上层代码从不直接提到某个芯片。
- **`ArduinoEtherCAT_HAL`** —— 芯片驱动实现的接口：寄存器 / DPRAM 访问、AL 状态与事件、
  DC 时间、SII EEPROM 握手、诊断。ETG.1000 的常量（`ST_*`、`EV_*`、`REG_*`）也在这里。
- **`AX58100_HAL`** —— AX58100 SPI PDI 驱动。
- **`LAN9252_HAL`** —— Microchip LAN9252 SPI 驱动（间接 ESC CSR + PRAM FIFO 访问）。

## 安装

把 `ArduinoEtherCATSlave` 文件夹拷到 Arduino sketchbook 的 `libraries` 目录
（或通过库管理器安装 zip）。

## 快速使用

`AX58100_HAL` 有三种配置方式。无论哪种，都是**先声明 HAL 对象，再包进
`ArduinoEtherCAT`** —— 后者才是应用使用的对象。

```cpp
#include <ArduinoEtherCAT.h>
#include <HAL/AX58100_HAL.h>
```

### 1. Config 结构体

```cpp
static AX58100_HAL::Config makeConfig() {
  AX58100_HAL::Config c;
  c.spi     = &SPI;
  c.pinSCK  = 5;
  c.pinMOSI = 21;
  c.pinMISO = 20;
  c.pinCS   = 22;
  c.pinIRQ  = 7;       // 不接就填 -1
  c.pinRST  = 4;       // 不接就填 -1
  c.clockHz = 4000000;
  return c;
}

AX58100_HAL ax58100{makeConfig()};     // ① 先声明 HAL 对象
ArduinoEtherCAT esc(ax58100);         // ② 再构造 EtherCAT 对象
```

### 2. 引脚列表

```cpp
// bus, SCK, MOSI, MISO, CS,
//      [IRQ, SYNC0, SYNC1, RSTn, EEP_DONE] = -1, [clockHz] = 4000000
AX58100_HAL ax58100(&SPI, 5, 21, 20, 22, 7, 10, 9, 4, 13, 4000000);
ArduinoEtherCAT esc(ax58100);
```

### 3. 默认构造，`begin()` 之前再配置

```cpp
AX58100_HAL ax58100;            // 暂时没有接线信息
ArduinoEtherCAT esc(ax58100);

void setup() {
  ax58100.config(&SPI, 5, 21, 20, 22, 7, 10, 9, 4, 13, 4000000);
  // 或 ax58100.config(makeConfig());
  Serial.begin(115200);
  if (!esc.begin()) Serial.println("no ESC answer");
}
```

三种方式最终都得到一份 `AX58100_HAL::Config`；引脚列表的参数顺序是
**SCK, MOSI, MISO, CS, IRQ, SYNC0, SYNC1, RSTn, EEP_DONE, clockHz**，
可选项默认 `-1`（未接）。`config()` 必须在 `esc.begin()` 之前调用。

`esc.begin()` 会探测 AX58100（自动试 SPI 模式），之后通用方法都可用：
`read8/16/32`、`writeBlock`、`alStatus()`、`alState()`、`dlStatus()`、
`linkUp(port)`、`systemTime()` 等等。

上层（EtherCAT 协议栈、PDO 映射、状态机）仍在你自己的代码里 —— 这个库只抽象
从站控制器的硬件。

## 增加其他芯片

写一个继承 `ArduinoEtherCAT_HAL` 的类，实现那些纯虚函数；然后在 sketch 里把
构造 HAL 的那两行换掉：

```cpp
LAN9252_HAL lan9252{...};   // 见内置的 LAN9252 驱动
ArduinoEtherCAT esc(lan9252);
```

其余代码不用改。

## API 一览

| 组 | 方法 |
| --- | --- |
| 生命周期 | `begin()`、`isReady()`、`hardReset()`、`holdReset()`、`resetAvailable()` |
| 寄存器 / DPRAM | `read8/16/32`、`readBlock`、`write8/16/32`、`writeBlock` |
| AL 状态 | `alControl`、`alStatus`、`alStatusCode`、`alState`、`stateName` |
| 链路 | `dlStatus()`、`linkUp(port)` |
| 事件 | `attachEventCallback`、`enableAlEventIrq`、`alEventMask`、`alEvent`、`poll`、`irqCount`… |
| DC | `systemTime()`、`dcStatus()` |
| SII EEPROM | `eepromReady`、`waitEepromReady`、`eepromOfferedToPdi`、`eepromAcquire`/`Release`、`eepromReadWord(s)` |
| 诊断 | `name()`、`printInfo(Stream&)`、`ramTest()` |

`ArduinoEtherCAT::active()` 返回当前的前端实例（工程里纯 C 的 SSC 硬件层通过
`escbr_*` 桥接使用它）。

## LAN9252_HAL 说明

- SPI **模式 0**；READ 指令 0x03 最高 30 MHz（默认时钟 4 MHz）。
- LAN9252 的 ESC 寄存器 / DPRAM 不是直接映射的：`read8/16/32` 和
  `write...` 对 ESC 内核 CSR 走 ECAT CSR 接口（0x300/0x304），对过程 RAM
  （0x1000..0x1FFF，4 kB）走 PRAM FIFO（0x308..0x314，0x000/0x020）。
- `begin()` 先轮询 BYTE_TEST（0x064 == 0x87654321），再等 HW_CFG.READY（bit 27）。
- 没有 EEP_DONE 引脚，所以 `eepromDoneLevel()` 返回 -1；用 `eepromReady()`
  （ESC CSR 0x0502 bit 12）。
- IRQ 引脚可以和 AX58100 一样挂中断（`attachInterrupt` CHANGE），但驱动没有
  配置 LAN9252 自己的中断使能（INT_EN）—— FreeRun 下 SSC 只用 AL event mask。
- **还没上过实板验证**（手上没有 LAN9252 板子）。寄存器序列依据 LAN9252
  datasheet（DS00001909 第 10/12 章）和 SOES 的 LAN9252 参考驱动。

## 注意事项

- AX58100 驱动使用 SPI 模式 3，2 字节寻址只覆盖 0x0000–0x1FFF（ESC 寄存器 +
  DPRAM 前 4 kB）；0x2000–0x3FFF 的 3 字节寻址模式未实现。
- AX58100 驱动在 ESP32-PICO-V3 上做过实板验证（INIT → PREOP → SAFEOP → OP）。
