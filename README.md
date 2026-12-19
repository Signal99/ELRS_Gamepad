# ELRS 接收机 → USB 游戏手柄（RP2040 · Liftoff）

![Platform](https://img.shields.io/badge/platform-RP2040-blue)
![Core](https://img.shields.io/badge/core-arduino--pico-green)
![HID](https://img.shields.io/badge/USB-HID%20Gamepad-orange)
![License](https://img.shields.io/badge/license-GPL--3.0-red)

把穿越机常用的 **ELRS 接收机** 输出的 **CRSF 信号**，转换成电脑能识别的 **USB HID 游戏手柄**，
让 [Liftoff](https://www.liftoff-game.com/) 等模拟器直接用你的遥控器飞穿越机。

- 运行硬件：**Waveshare RP2040 One**（RP2040，板载 USB-A 口）
- 输入：ELRS 接收机的 CRSF 串口（420000 8N1）
- 输出：USB HID 游戏手柄（6 轴 × 16 bit + 32 按键，另含 1 个未使用的 POV 帽，最高 250 Hz 报告率）

> 本项目基于 `arduino-pico`（earlephilhower）内核与内核自带的 `Joystick` 库，无需额外的 HID 库。
> 仓库仅包含**已在实机验证**的这一个实现（开发板：Waveshare RP2040 One）。

---

## 目录

- [特性](#特性)
- [硬件要求](#硬件要求)
- [接线](#接线)
- [ELRS 接收机端准备](#elrs-接收机端准备)
- [软件环境（Arduino IDE）](#软件环境arduino-ide)
- [编译与烧录](#编译与烧录)
- [预编译固件（Releases）](#预编译固件releases)
- [在 Liftoff 中校准](#在-liftoff-中校准)
- [通道映射](#通道映射)
- [排错](#排错)
- [关键实现说明](#关键实现说明)
- [仓库结构](#仓库结构)
- [许可证与致谢](#许可证与致谢)

---

## 特性

- **即插即用**：RP2040 One 的 USB-A 口直插电脑，枚举为标准游戏手柄（免驱）。
- **低延迟**：HID 报告率最高 **250 Hz**（4 ms 轮询），满足模拟器需求。
- **直通映射**：通道号与手柄轴号一一对应（CH1→AXIS0 …），直观、易排查。
- **状态指示**：板载 WS2812B 蓝灯常亮 = CRSF 链路已连接。
- **自带诊断**：内置 `DEBUG_CHANNELS`、`RAW_UART_DUMP`、`AUTO_SCAN`、`SELF_TEST` 四个可选诊断开关。
- **依赖随附**：`libraries/` 已附带所需第三方库，克隆即可编译。

---

## 硬件要求

| 项目 | 说明 |
|---|---|
| 主控板 | Waveshare **RP2040 One**（其他 RP2040 板需修改引脚与 LED 定义） |
| 接收机 | 任意支持 **CRSF 输出** 的 ELRS 接收机（如 HappyModel EP1/EP2、BetaFPV、RadioMaster RP 系列） |
| 遥控器 | 与接收机对频的 ELRS 遥控器 |
| 电脑 | Windows / Linux / macOS，装有 Liftoff |

---

## 接线

| RP2040 One 引脚 | 功能 | 接到 ELRS 接收机 |
|---|---|---|
| **GP4** | UART1 **TX** | **RX** 引脚 |
| **GP5** | UART1 **RX** | **TX** 引脚 |
| GND | 地 | GND |
| 3V3 或 5V | 供电 | VCC（按接收机标注选 5V 或 3.3V） |

接线要点：

- **交叉连接**：本机 `TX(GP4)` 接接收机 `RX`，本机 `RX(GP5)` 接接收机 `TX`。
- GPIO 为 3.3V 电平，ELRS 接收机 CRSF 也是 3.3V，**无需电平转换**。
- 接收机一般用 **5V** 供电（以丝印为准），务必与 RP2040 **共地**。
- RP2040 One 的 **USB-A 口直插电脑**，作为游戏手柄枚举。

> 引脚定义集中在 [`board_rp2040_one.h`](ELRS_Liftoff_Gamepad_TinyUSB/board_rp2040_one.h)，
> 换板子时只需改这里的 `CRSF_TX` / `CRSF_RX` / `LED_PIN`。

---

## ELRS 接收机端准备

1. 接收机先与遥控器**对频（绑定）**。
2. 输出协议确认为 **CRSF**（默认即是；不要选 SBUS / MSP / 反相 CRSF）。
3. UART 波特率保持默认 **420000**（本程序已按此设置）。

> 若接收机被配置成了其他协议/波特率，可启用固件内的 `AUTO_SCAN` 诊断开关自动扫描。

---

## 软件环境（Arduino IDE）

> ⚠️ **关键**：本项目使用 **arduino-pico（earlephilhower）内核**，不是 Arduino Mbed OS 内核；
> 且 `USB Stack` 必须保持默认的 **Pico SDK**（`Joystick` 库与 Adafruit TinyUSB 互斥）。

1. 安装 [Arduino IDE 2.x](https://www.arduino.cc/en/software)。
2. `文件 → 首选项 → 附加开发板管理器网址`，填入：

   ```
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

3. `工具 → 开发板 → 开发板管理器`，搜索 **Raspberry Pi Pico/RP2040**，安装（作者 Earle F. Philhower）。
4. `工具 → 开发板`，选择 **Waveshare RP2040 One**（本工程实测板型）。
5. `工具 → USB Stack`，确认为 **Pico SDK**（默认；**不要**选 Adafruit TinyUSB）。
6. 安装依赖库，二选一：

   **方式 A（推荐，本仓库已附带）**
   - 把本仓库 `libraries/` 下的 3 个文件夹（`CrsfSerial`、`crc8`、`Adafruit_NeoPixel`）
     复制到你的 Arduino 库目录（默认 `~/Arduino/libraries/`）。
   - 直接用 Arduino IDE 打开
     [`ELRS_Liftoff_Gamepad_TinyUSB.ino`](ELRS_Liftoff_Gamepad_TinyUSB/ELRS_Liftoff_Gamepad_TinyUSB.ino)。

   **方式 B（库管理器）**
   - `工具 → 管理库`：安装 **CrsfSerial**（作者 CapnBry）、**Adafruit NeoPixel**。
   - `crc8` 请从本仓库 `libraries/crc8` 复制到 `~/Arduino/libraries/`。
   - `Joystick` 为内核自带，**无需安装**。

> 也可以把本仓库根目录直接设为 Arduino 的 **Sketchbook location**，
> 这样 `libraries/` 与 sketch 都会被自动找到，无需手动复制。
>
> 若使用其他 RP2040 板（如 Raspberry Pi Pico），需修改 [`board_rp2040_one.h`](ELRS_Liftoff_Gamepad_TinyUSB/board_rp2040_one.h)
> 的引脚与 LED 定义（Pico 板载 GP16 上没有 WS2812），并自行验证。

---

## 编译与烧录

1. 打开 `ELRS_Liftoff_Gamepad_TinyUSB.ino`，点击 **上传（→）**。
2. 首次烧录：**按住板载 BOOT 键**插入 USB，出现 `RPI-RP2` 盘符后松开，把编译出的 `.uf2` 拖入该盘符；
   之后可直接在 IDE 里点“上传”（内核支持自动复位），无需再按 BOOT。

烧录成功后，系统会识别出一个通用游戏手柄（设备名 `Waveshare RP2040 One`）。

---

## 预编译固件（Releases）

不想自己编译？可直接从 [Releases](../../releases) 下载最新的
`ELRS_Liftoff_Gamepad_TinyUSB_*.uf2`，按下面步骤烧录：

1. **按住板载 BOOT 键**插入 USB，电脑出现 `RPI-RP2` 盘符后松开；
2. 把 `.uf2` 文件拖入该盘符；
3. 板子自动重启，系统识别为游戏手柄（LED 蓝灯常亮 = 已收到 CRSF）。

> 预编译固件对应的开发板为 **Waveshare RP2040 One**（USB 名称 `Waveshare RP2040 One`，
> VID:PID `2e8a:103a`）。若用其他 RP2040 板，请按上面的步骤自行编译。

---

## 在 Liftoff 中校准

1. Liftoff → `Settings → Controller`。
2. 依次绑定四个主控制：

   | 功能 | 来源通道 |
   |---|---|
   | **Roll（横滚）** | 副翼 CH1 |
   | **Pitch（俯仰）** | 升降 CH2 |
   | **Throttle（油门）** | 油门 CH3 |
   | **Yaw（偏航）** | 方向 CH4 |

3. 轴方向相反时，在 Liftoff 里点 **Invert**，或回本工程调整映射。
4. 拨杆可绑定到按键（按钮 0~7，对应 CH5~CH12）用于“解锁 / 复位”等。

---

## 通道映射

默认按 **AETR** 顺序、**通道号直通**映射到手柄轴：

| CRSF 通道 | 含义 | 手柄轴（Joystick 方法） | 浏览器页面轴 |
|---|---|---|---|
| CH1 | 副翼 Roll | `X` | AXIS0 |
| CH2 | 升降 Pitch | `Y` | AXIS1 |
| CH3 | 油门 Throttle | `Z` | AXIS2 |
| CH4 | 方向 Yaw | `sliderLeft`（Rx） | AXIS3 |
| CH5 | Aux1 | `sliderRight`（Ry） | AXIS4 |
| CH6 | Aux2 | `Zrotate`（Rz） | AXIS5 |
| CH5~CH12 | Aux1~Aux8 | `setButton` 按键 0~7 | 按钮 |

> 各轴在 Liftoff 里可自由重新绑定；通道→轴映射、行程端点与按键阈值集中配置在
> [`calibration.h`](ELRS_Liftoff_Gamepad_TinyUSB/calibration.h) 的 `axis_map[]` / `btn_map[]`。

---

## 排错

**摇杆打不满 / 越界**
- 取消注释 `.ino` 顶部的 `#define DEBUG_CHANNELS`，重新烧录，串口监视器（115200）观察 `CH1~CH6` 实际值；
- 把 `calibration.h` 中 `axis_map[]` 对应条目的 `low_ep / high_ep` 改成实测行程端点。

**板载灯不亮（链路未建立）**
- 检查接线：GP4↔接收机 RX、GP5↔接收机 TX、GND 共地、接收机已供电并已对频；
- 确认接收机输出为 CRSF 且波特率 420000（可用 `AUTO_SCAN` 诊断）。

**电脑识别不到手柄**
- 确认用的是 **arduino-pico（earlephilhower）内核**，且 `USB Stack = Pico SDK`；
- 换一根数据线；确认 USB-A 口插紧。

**编译报 `Joystick is not compatible with Adafruit TinyUSB`**
- 说明 `USB Stack` 被改成了 Adafruit TinyUSB，改回 **Pico SDK** 即可。

**数值乱跳 / 错乱**
- 若你改过 HID 报告率，请同时修改 `usb_hid_poll_interval`（见下一节），二者必须匹配。

---

## 关键实现说明

本工程在调试中解决过几个隐蔽问题，**这些代码是有意为之，修改时请勿回退**：

1. **HID 报告率 250 Hz + 端点轮询间隔**
   `.ino` 中 `int usb_hid_poll_interval = HID_INTERVAL_MS;`（4 ms）覆盖了 arduino-pico 内核默认的 10 ms（100 Hz）。
   若只把报告发送频率提到 250 Hz 而不改轮询间隔，报告会在端点 FIFO 里积压溢出，
   导致主机读到**错乱数值**。二者必须一起改。

2. **CRSF 串口在 `setup()` 内单次构造**
   `CrsfSerial *crsf` 指向 `setup()` 内的静态实例。全局对象会在 `main()` 之前构造，
   那时系统时钟未稳定，`begin(420000)` 会算错波特率；且重复 `begin()` 是随机卡死的根因。

3. **HID 报告限速**
   `packetChannels()` 中 `hidNow - hidLast >= HID_INTERVAL_MS` 把报告限速到 250 Hz，与轮询间隔匹配。

4. **非阻塞 HID 发送**
   `packetChannels()` 在调用 `Joystick.send_now()` 前先用 `tud_hid_ready()` 检查 HID IN 端点；
   该库内部的 `USB.HIDReady()` 在主机未及时轮询时会忙等（最长 500 ms），此检查避免主循环被卡住。

---

## 仓库结构

```
ELRSGamepadForGithub/
├── README.md                          # 本说明
├── README_EN.md                       # English README
├── CHANGELOG.md                       # 版本记录
├── LICENSE                            # GPL-3.0
├── .gitignore
├── docs/
│   └── images/                        # 接线图 / 实物图（自行添加）
├── ELRS_Liftoff_Gamepad_TinyUSB/      # Arduino sketch
│   ├── ELRS_Liftoff_Gamepad_TinyUSB.ino
│   ├── board_rp2040_one.h             # 引脚 / LED 定义
│   └── calibration.h                  # 通道映射 / 行程端点 / 按键配置
└── libraries/                         # 随附的第三方库（复制到 ~/Arduino/libraries/ 使用）
    ├── CrsfSerial/                    # GPL-3.0
    ├── crc8/                          # GPL-3.0（CrsfSerial 依赖）
    └── Adafruit_NeoPixel/             # LGPL-3.0
```

---

## 许可证与致谢

- 本项目代码以 **GPL-3.0** 发布（因依赖的 CrsfSerial 为 GPL-3.0），详见 [LICENSE](LICENSE)。
- 第三方库：
  - [CapnBry/CRServoF (CrsfSerial)](https://github.com/CapnBry/CRServoF) — GPL-3.0
  - [adafruit/Adafruit_NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) — LGPL-3.0
  - 内核自带 Joystick 库：[earlephilhower/arduino-pico](https://github.com/earlephilhower/arduino-pico)
- 感谢 [ExpressLRS](https://github.com/ExpressLRS/ExpressLRS) 社区与 CRSF 协议生态。
