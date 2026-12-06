# Changelog

本项目的重要变更都会记录在此文件中。

## [1.0.0] - 2026-10-17

首个正式版本。

### Added

- ELRS 接收机 CRSF 信号 → USB HID 游戏手柄（Waveshare RP2040 One）。
- 基于 arduino-pico（earlephilhower）内核与内置 `Joystick` 库，无需额外 HID 库。
- 直通通道映射：CH1→AXIS0 … CH4→AXIS3；CH5~CH12 → 按键 0~7。
- **250 Hz** HID 报告率，并覆盖端点轮询间隔（`usb_hid_poll_interval = 4`）。
- 板载 WS2812B 蓝灯指示 CRSF 链路状态。
- 可选诊断开关：`DEBUG_CHANNELS`、`RAW_UART_DUMP`、`AUTO_SCAN`、`SELF_TEST`。

### Fixed

- 全局构造 `CrsfSerial` 导致 420000 波特率计算错误（改为 `setup()` 内单次构造）。
- 串口重复 `begin()` 引起的随机卡死。
- HID 报告率与端点轮询间隔不匹配引起的数值错乱。

### Release 资产

- `ELRS_Liftoff_Gamepad_TinyUSB_v1.0.0.uf2`（176,640 字节）
- 目标开发板：**Waveshare RP2040 One**（USB `Waveshare RP2040 One`，VID:PID `2e8a:103a`）
- SHA256：`f796db20427a257d8852ab138b3f52ec55417aef76b5dec6f79875967aa2023c`
