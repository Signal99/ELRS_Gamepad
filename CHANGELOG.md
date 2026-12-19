# Changelog

本项目的重要变更都会记录在此文件中。

## [1.1.0] - 2026-12-20

代码优化与健壮性改进，功能、通道映射与报告时序保持不变。

### Changed

- 代码重构：通道→轴映射、行程端点与按键阈值集中到 `calibration.h` 的
  `axis_map[]` / `btn_map[]`，`packetChannels()` 按表循环更新。
- `CrsfSerial` 改为 `setup()` 内静态实例，避免堆分配；移除未使用的校准宏。
- HID 发送间隔与端点轮询间隔统一由 `HID_INTERVAL_MS` 定义，避免两处不一致。
- `packetChannels()` 发送 HID 前用 `tud_hid_ready()` 做非阻塞检查，避免 `USB.HIDReady()`
  在主机未及时轮询时忙等（最长 500 ms）阻塞主循环。
- 增加配置健壮性保护：`crsfToAxis()` 在端点相等时回中（避免除零），
  `axis_map[]` / `btn_map[]` 的通道号校验 1~16，配置错误时跳过而不越界读取。

### Release 资产

- `ELRS_Liftoff_Gamepad_TinyUSB_v1.1.0.uf2`（176,640 字节，由优化后的源码重新编译）
- 目标开发板：**Waveshare RP2040 One**（USB `Waveshare RP2040 One`，VID:PID `2e8a:103a`）
- SHA256：`c17ef5dcc3ef79531c41004ed5a3078d9e8a19d88e720429841fa173ca41e29a`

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
