#ifndef BOARD_RP2040_ONE_H
#define BOARD_RP2040_ONE_H

/*
 * Waveshare RP2040 One 板级定义
 * ---------------------------------
 * 本文件针对微雪 RP2040 One 硬件做了固定配置，无需再选择板卡 ID。
 *
 * 引脚接线（与 ELRS 接收机交叉连接）：
 *   GP4  = UART1 TX  -> 接 ELRS 接收机的 RX
 *   GP5  = UART1 RX  -> 接 ELRS 接收机的 TX
 *
 * 注意：RP2040 One 的 USB-A 口直插电脑，作为 USB HID 游戏手柄枚举，
 *       与下面这个 UART1（CRSF 串口）完全是两回事，不要混淆。
 */

#include <Adafruit_NeoPixel.h>

// CRSF 串口引脚（UART1 默认引脚）
#define CRSF_TX 4   // GP4  -> ELRS 接收机 RX
#define CRSF_RX 5   // GP5  -> ELRS 接收机 TX

// 板载 WS2812B 指示灯（GP16）
#define LED_PIN   16
#define LED_COUNT 1

// 颜色为 GRB 顺序（板载灯珠），800kHz 时序
Adafruit_NeoPixel pixels(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

void boardSetup() {
  pixels.begin();
  pixels.setBrightness(32);  // 亮度 0~255，可按需调整
  pixels.clear();
  pixels.show();
}

void led_off() {
  pixels.setPixelColor(0, pixels.Color(0, 0, 0));
  pixels.show();
}

void led_on() {
  // 蓝色常亮 = CRSF 链路已连接（收到通道数据）
  pixels.setPixelColor(0, pixels.Color(0, 0, 255));
  pixels.show();
}

#endif  // BOARD_RP2040_ONE_H
