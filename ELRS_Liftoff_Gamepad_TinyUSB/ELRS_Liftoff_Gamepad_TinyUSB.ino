/*
 * ELRS 接收机 -> USB 游戏手柄 转换器（Liftoff 穿越机模拟器）
 * —— arduino-pico（earlephilhower）内核 + 内置 Joystick 库（TinyUSB）
 * =====================================================================
 *
 * 硬件：Waveshare RP2040 One（RP2040）
 *   - GP4 (UART1 TX) -> ELRS 接收机 RX
 *   - GP5 (UART1 RX) -> ELRS 接收机 TX
 *   - GND            -> ELRS 接收机 GND
 *   - 3V3 / 5V       -> ELRS 接收机 VCC（按接收机供电要求选择）
 *   - USB-A 口直插电脑，枚举为 USB HID 游戏手柄，供 Liftoff 识别
 *
 * 原理：ELRS 接收机通过 CRSF 协议（420000 8N1）持续输出 RC 通道，
 *       本程序解析这些通道，映射为 USB HID 手柄的 6 轴 × 16bit + 32 按键。
 *
 * 依赖库（已随本工程附带于 libraries/ 目录）：
 *   - CrsfSerial        https://github.com/CapnBry/CRServoF      (GPL-3.0)
 *   - crc8              CrsfSerial 的 CRC 依赖
 *   - Adafruit_NeoPixel https://github.com/adafruit/Adafruit_NeoPixel (LGPL-3.0)
 * 内核自带：SerialUART、Joystick（无需额外安装）。
 *
 * 开发板：Arduino IDE -> 开发板管理器安装 "Raspberry Pi Pico/RP2040"
 *         （earlephilhower），开发板选 "Waveshare RP2040 One"，
 *         USB 栈保持默认 "Pico SDK"（不要选 Adafruit TinyUSB）。
 *
 * 许可证：GPL-3.0（详见仓库 LICENSE）。
 */

#include <CrsfSerial.h>
#include <Joystick.h>       // arduino-pico 内置游戏手柄（TinyUSB HID）

#include <SerialUART.h>     // SerialUART 类
#include <hardware/uart.h>  // uart0 / uart1 实例宏

#include "board_rp2040_one.h"
#include "calibration.h"

// 取消注释可把通道值打印到串口监视器（波特率 115200）用于标定
// 注意：DEBUG_CHANNELS 只在解析到“有效 CRSF 帧”后才会打印；
//       如果完全收不到数据，请改用下面的 RAW_UART_DUMP 看原始字节。
//#define DEBUG_CHANNELS

// 原始字节回显：不经 CrsfSerial 解析，直接把 GP5 收到的每个字节以 HEX 打印到串口。
// 用于排查“到底有没有数据进来、是不是乱码”（排查接线/波特率用）。
// 本开关会覆盖 DEBUG_CHANNELS 与 SELF_TEST 的 loop 行为，排查时二选一启用。
//#define RAW_UART_DUMP

// 自动扫描：依次尝试多种 波特率 × 反相 组合，统计每种下能解析出的有效 CRSF 帧数，
// 用于自动确定接收机到底在用什么格式输出（结果打印到 115200 串口）。
// 诊断用；确定后建议把接收机改成标准 CRSF 420000，或据此固定波特率。
//#define AUTO_SCAN

// 自检模式：当没有 CRSF 链路时，让 6 个轴自动来回摆动、按键交替按下，
// 方便在没有接收机的情况下，用浏览器手柄测试页 / joy.cpl 验证 USB HID 通路。
// 有 ELRS 信号时会自动切回真实数据（自检仅在链路断开时运行）。
// 正式版默认关闭；如需“掉线后自动摆动”提示，取消注释即可。
//#define SELF_TEST

// CRSF 串口：RP2040 One 的 UART1，显式映射到 GP4(TX)/GP5(RX)
// （arduino-pico 的 Serial2 默认引脚是 GP8/GP9，故这里用 uart1 + 指定引脚）
SerialUART crsfPort(uart1, CRSF_TX, CRSF_RX);
// 注意：不用全局 CrsfSerial 对象，改用指针在 setup() 里 new。
// 原因：CrsfSerial 的构造函数会调用 port.begin(420000)，而全局对象在 main() 之前
// 就开始构造，那时系统时钟还没稳定，波特率会算错；且重复 begin 是随机卡死的根因。
// 因此统一在 setup() 里构造一次，确保 begin() 只发生在时钟稳定之后。
CrsfSerial *crsf = nullptr;

// 覆盖 arduino-pico 内核默认的 USB HID 轮询间隔（默认 10ms = 100Hz）。
// 要发 250Hz 报告，必须把 HID 端点 bInterval 也调到 4ms，否则报告会在端点
// FIFO 里积压/溢出，导致主机读到错乱数值（这就是之前“数值乱”的根因）。
int usb_hid_poll_interval = 4;  // 4ms = 250Hz

#ifdef AUTO_SCAN
// 有效通道帧计数（AUTO_SCAN 用它统计每种配置下解析出的帧数）
volatile uint32_t g_frameCount = 0;
#endif

// 将 CRSF 通道值（us）按标定端点映射到手柄轴满量程
static int crsfToAxis(int channelValue, int lowEp, int highEp) {
  return (int)map(channelValue, lowEp, highEp, JOYSTICK_LOW, JOYSTICK_HIGH);
}

/***
 * 每收到一帧新的通道数据都会调用本回调。
 * 在这里把各通道映射到手柄轴 / 按键。
 ***/
void packetChannels() {
#ifdef AUTO_SCAN
  g_frameCount++;  // 统计有效通道帧
#endif

  // ---- 主摇杆 4 通道（AETR，按通道号直通映射）----
  // 直通：CH1→AXIS0  CH2→AXIS1  CH3→AXIS2  CH4→AXIS3（通道号与轴号一一对应，最直观）
  // 浏览器轴位：AXIS0=X(左杆左右)  AXIS1=Y(左杆上下)
  //            AXIS2=Z(右杆左右)  AXIS3=Rx(右杆上下)
  // 如需 Mode 2 手感，可在 Liftoff 里按需重新绑定，这里只保证通道顺序直通。
  // CH1 副翼 Roll     -> X 轴（AXIS0）
  Joystick.X(crsfToAxis(crsf->getChannel(1), CHANNEL_1_LOW_EP, CHANNEL_1_HIGH_EP));

  // CH2 升降 Pitch    -> Y 轴（AXIS1）
  Joystick.Y(crsfToAxis(crsf->getChannel(2), CHANNEL_2_LOW_EP, CHANNEL_2_HIGH_EP));

  // CH3 油门 Throttle -> Z 轴（AXIS2）
  Joystick.Z(crsfToAxis(crsf->getChannel(3), CHANNEL_3_LOW_EP, CHANNEL_3_HIGH_EP));

  // CH4 方向 Yaw      -> sliderLeft 轴（HID Rx = AXIS3）
  Joystick.sliderLeft(crsfToAxis(crsf->getChannel(4), CHANNEL_4_LOW_EP, CHANNEL_4_HIGH_EP));

  // ---- 附加轴（Aux）----
  // CH5 Aux1 -> sliderRight（HID Ry）
  Joystick.sliderRight(crsfToAxis(crsf->getChannel(5), CHANNEL_5_LOW_EP, CHANNEL_5_HIGH_EP));

  // CH6 Aux2 -> Zrotate（HID Rz）
  Joystick.Zrotate(crsfToAxis(crsf->getChannel(6), CHANNEL_6_LOW_EP, CHANNEL_6_HIGH_EP));

  // ---- 辅助开关 -> 手柄按键 ----
  // 多段开关可在 calibration.h 的 btn_map[] 里配置：
  // 通道值落在 [lower_bound, upper_bound] 内时按键为按下。
  // setButton() 的按键编号为 0~31。
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    btn_config *c = &btn_map[i];
    int ch = crsf->getChannel(c->channel);
    bool pressed = (ch >= c->lower_bound && ch <= c->upper_bound);
    if (c->invert) {
      pressed = !pressed;
    }
    Joystick.setButton(c->id, pressed);
  }

#ifdef DEBUG_CHANNELS
  // 每 200ms 打印一次（限速，避免刷爆 USB CDC 导致阻塞/卡死）
  static uint32_t dbgLast = 0;
  uint32_t dbgNow = millis();
  if (dbgNow - dbgLast >= 200) {
    dbgLast = dbgNow;
    Serial.print("CH1="); Serial.print(crsf->getChannel(1));
    Serial.print(" CH2="); Serial.print(crsf->getChannel(2));
    Serial.print(" CH3="); Serial.print(crsf->getChannel(3));
    Serial.print(" CH4="); Serial.print(crsf->getChannel(4));
    Serial.print(" CH5="); Serial.print(crsf->getChannel(5));
    Serial.print(" CH6="); Serial.print(crsf->getChannel(6));
    Serial.println();
  }
#endif

  // 提交一帧 HID 报告（已 useManualSend(true)，必须手动调用）
  // 限速到约 250Hz（4ms）；配合上面的 usb_hid_poll_interval=4 才能稳定。
  static uint32_t hidLast = 0;
  uint32_t hidNow = millis();
  if (hidNow - hidLast >= 4) {
    hidLast = hidNow;
    Joystick.send_now();
  }
}

void crsfLinkUp() {
  led_on();  // 蓝灯：CRSF 链路已连接
}

void crsfLinkDown() {
  led_off();  // 灭灯：链路断开 / 掉线
}

#ifdef AUTO_SCAN
/***
 * 自动扫描：依次尝试多种波特率 × 反相组合，
 * 每种采样一小段时间，统计能解析出的有效 CRSF 通道帧数，
 * 从而确定接收机实际的输出格式。返回 true 表示已找到有效配置。
 ***/
bool runAutoScan() {
  struct candidate_t {
    uint32_t baud;
    bool invert;
    const char *label;
  };

  static const candidate_t candidates[] = {
    {420000, false, "CRSF 420000 8N1（ELRS 标准）"},
    {420000, true,  "CRSF 420000 8N1 反相"},
    {400000, false, "400000 8N1"},
    {250000, false, "250000 8N1"},
    {115200, false, "115200 8N1"},
    {100000, false, "100000 8N1"},
    {100000, true,  "100000 8N1 反相（疑似 SBUS）"},
  };
  const int n = sizeof(candidates) / sizeof(candidates[0]);

  Serial.println();
  Serial.println("=== 自动扫描接收机输出格式 ===");
  Serial.println("（每种采样约 400ms，请保持遥控器开机且摇杆有输入）");

  // 400ms 内至少这么多帧才算“真正有效”。真实 CRSF 链路可达几十~几百帧；
  // 而偶发的 CRC 巧合通常只有 0~2 帧，设阈值可避免把误检当成有效。
  const uint32_t MIN_SCAN_FRAMES = 8;

  int bestIdx = 0;
  uint32_t bestCount = 0;

  for (int i = 0; i < n; i++) {
    const candidate_t &c = candidates[i];

    // 先停止串口，再设反相，再按新波特率启动（setInvertRX 必须在 begin 前）
    crsfPort.end();
    crsfPort.setInvertRX(c.invert);
    crsfPort.begin(c.baud);

    g_frameCount = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 400) {
      crsf->loop();
    }

    Serial.print("[");
    Serial.print(i);
    Serial.print("] ");
    Serial.print(c.label);
    Serial.print("  ->  有效帧数: ");
    Serial.print(g_frameCount);
    Serial.println(g_frameCount >= MIN_SCAN_FRAMES ? "   <== 有效" : "");

    if (g_frameCount > bestCount) {
      bestCount = g_frameCount;
      bestIdx = i;
    }
  }

  bool found = (bestCount >= MIN_SCAN_FRAMES);

  // 恢复到最佳配置；若未达到阈值，回到标准 420000
  if (found) {
    const candidate_t &best = candidates[bestIdx];
    crsfPort.end();
    crsfPort.setInvertRX(best.invert);
    crsfPort.begin(best.baud);
  } else {
    crsfPort.end();
    crsfPort.setInvertRX(false);
    crsfPort.begin(420000);
  }

  Serial.println();
  if (found) {
    Serial.print(">>> 检测到有效 CRSF：");
    Serial.println(candidates[bestIdx].label);
    Serial.println(">>> 已锁定该配置。若想用标准 420000，请把接收机输出改成 CRSF/420000 后重新上电。");
  } else {
    Serial.println(">>> 未检测到可靠 CRSF（各候选帧数均 < 8，可能全是误检）。");
    Serial.println(">>> 常见原因：接收机处于 SBUS 模式 / 波特率不在候选列表 / 无数据。");
    Serial.println(">>> 请把接收机输出协议改成 CRSF、波特率 420000 后重新上电。");
  }
  Serial.println("=== 扫描结束 ===");
  return found;
}
#endif

#ifdef SELF_TEST
/***
 * 自检：没有 CRSF 链路时运行，让轴摆动 + 按键翻转，
 * 用于在没有接收机的情况下验证 USB HID 输出是否正常。
 ***/
void runSelfTest() {
  static uint32_t lastReport = 0;
  static bool ledState = false;
  uint32_t now = millis();

  // 限制报告速率约 100Hz，避免刷爆 USB
  if (now - lastReport < 10) {
    return;
  }
  lastReport = now;

  // 三角波：0~2s 从 -32767 升到 +32767，2~4s 降回，周期 4s
  int phase = (int)(now % 4000);
  int val = (phase < 2000)
              ? (int)map(phase, 0, 1999, JOYSTICK_LOW, JOYSTICK_HIGH)
              : (int)map(phase, 2000, 3999, JOYSTICK_HIGH, JOYSTICK_LOW);

  // 6 轴一起摆动，方便肉眼确认每个轴都在动
  Joystick.X(val);
  Joystick.Y(val);
  Joystick.Z(val);
  Joystick.Zrotate(val);
  Joystick.sliderLeft(val);
  Joystick.sliderRight(val);

  // 每 500ms 翻转 4 个按键（按键沿用于触发浏览器 gamepadconnected）
  bool pressed = ((now / 500) % 2) == 1;
  for (uint8_t i = 0; i < 4; i++) {
    Joystick.setButton(i, pressed);
  }

  Joystick.send_now();

  // LED 每 250ms 闪烁，提示当前处于自检模式（未建立 CRSF 链路）
  bool wantLed = ((now / 250) % 2) == 0;
  if (wantLed != ledState) {
    ledState = wantLed;
    if (wantLed) {
      led_on();
    } else {
      led_off();
    }
  }
}
#endif

void setup() {
  Serial.begin(115200);

  boardSetup();
  led_off();

  // 【关键】在 setup()（此时内核时钟已稳定）里构造 CrsfSerial，
  // 让 port.begin(420000) 只发生一次、且发生在正确时钟下。
  // 之前的做法是全局构造 + 这里重复 begin，重复初始化可能是卡死来源，已改为单次构造。
  crsf = new CrsfSerial(crsfPort, CRSF_BAUDRATE);

  // 启动 USB 游戏手柄（会重新枚举 USB）
  Joystick.begin();
  Joystick.use16bit();       // 轴采用 16 位有符号：-32767 ~ 32767
  Joystick.useManualSend(true);  // 关闭自动发送，统一在 packetChannels 里发送
  Joystick.send_now();       // 先发一帧全零报告，让电脑立刻枚举到手柄

  // 注册 CrsfSerial 回调
  crsf->onPacketChannels = &packetChannels;
  crsf->onLinkUp = &crsfLinkUp;
  crsf->onLinkDown = &crsfLinkDown;
}

void loop() {
#ifdef RAW_UART_DUMP
  // 原始字节回显：把 GP5 收到的每个字节以 HEX 打印（CRSF 帧应以 C8 开头）
  while (crsfPort.available()) {
    uint8_t b = crsfPort.read();
    if (b < 0x10) {
      Serial.print('0');
    }
    Serial.print(b, HEX);
    Serial.print(' ');
  }
#else
#ifdef AUTO_SCAN
  // 上电约 5 秒后扫描一次；若没找到有效配置，之后每 5 秒重扫，
  // 直到锁定到有效 CRSF 为止（这样即使打开串口较晚也能看到结果）。
  static bool locked = false;
  static uint32_t lastScanMs = 0;
  if (!locked && (millis() - lastScanMs >= 5000)) {
    lastScanMs = millis();
    locked = runAutoScan();
  }
#endif

  // 必须周期性调用 crsf->loop() 以解析串口数据
  if (crsf) {
    crsf->loop();
  }

#ifdef SELF_TEST
  // 没有 CRSF 链路时运行自检；有链路时由 packetChannels() 发送真实数据
  if (!crsf->isLinkUp()) {
    runSelfTest();
  }
#endif
#endif  // RAW_UART_DUMP
}
