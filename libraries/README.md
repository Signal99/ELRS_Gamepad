# 第三方库说明

本目录随附的库均为第三方开源库，**保留其原始许可证与版权**。分发/修改时请勿删除各库内的许可证或版权声明。

| 目录 | 上游项目 | 许可证 |
|---|---|---|
| `CrsfSerial/` | [CapnBry/CRServoF](https://github.com/CapnBry/CRServoF) | GPL-3.0 |
| `crc8/` | [CapnBry/CRServoF](https://github.com/CapnBry/CRServoF) | GPL-3.0 |
| `Adafruit_NeoPixel/` | [adafruit/Adafruit_NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) | LGPL-3.0（见 `COPYING`） |

## 用法

把本目录下的文件夹整体复制到 Arduino 库目录（默认 `~/Arduino/libraries/`）：

```
~/Arduino/libraries/
├── CrsfSerial/
├── crc8/
└── Adafruit_NeoPixel/
```

> 也可以直接使用 Arduino 库管理器安装 `CrsfSerial` 与 `Adafruit NeoPixel`，
> 仅 `crc8` 需要从本目录手动复制。

## 说明

- `CrsfSerial` 与 `crc8` 来自 CRServoF 项目（GPL-3.0），本仓库以其原始形式附带。
- 本项目整体以 GPL-3.0 发布（见仓库根目录 `LICENSE`）。
