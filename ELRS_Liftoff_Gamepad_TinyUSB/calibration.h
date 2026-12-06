#ifndef CALIBRATION_H
#define CALIBRATION_H

/*
 * 通道校准与按键映射
 * ---------------------------------
 * ELRS/CRSF 接收机输出的 RC 通道经 CrsfSerial 库换算后，
 * 范围约为 1000 ~ 2000 us（实际端点会因遥控器行程略有出入）。
 *
 * 下面的 LOW_EP / HIGH_EP 是各通道的“行程端点”标定值：
 *  - 默认按 CRSF 理论行程取 989 / 2011；
 *  - 若在 Liftoff 中摇杆打不满或越界，可用串口监视器观察
 *    crsf->getChannel(n) 的实际值（见 .ino 的 DEBUG_CHANNELS），把这里的端点改成实测值。
 */

#define CHANNEL_1_LOW_EP  989
#define CHANNEL_1_HIGH_EP 2011

#define CHANNEL_2_LOW_EP  989
#define CHANNEL_2_HIGH_EP 2011

#define CHANNEL_3_LOW_EP  989
#define CHANNEL_3_HIGH_EP 2011

#define CHANNEL_4_LOW_EP  989
#define CHANNEL_4_HIGH_EP 2011

#define CHANNEL_5_LOW_EP  989
#define CHANNEL_5_HIGH_EP 2011

#define CHANNEL_6_LOW_EP  989
#define CHANNEL_6_HIGH_EP 2011

#define CHANNEL_7_LOW_EP  989
#define CHANNEL_7_HIGH_EP 2011

#define CHANNEL_8_LOW_EP  989
#define CHANNEL_8_HIGH_EP 2011

// 三段开关典型位置（us）
#define CHANNEL_AUX_SW_LOW   1000
#define CHANNEL_AUX_SW_MID   1510
#define CHANNEL_AUX_SW_HIGH  2011

// 手柄摇杆轴的满量程（16 位有符号）
#define JOYSTICK_LOW  (-32767)
#define JOYSTICK_HIGH 32767

// 开关判定阈值
#define CHANNEL_AUX_SW_LOW_MAP  LOW
#define CHANNEL_AUX_SW_HIGH_MAP HIGH

/*
 * 按键配置结构
 * 当通道值落在 [lower_bound, upper_bound] 区间内（含边界）时，
 * 对应按键输出 HIGH（invert 为 true 时反转）。
 */
typedef struct btn_config {
  byte channel;      // CRSF 通道号（1~16）
  byte id;           // 手柄按键编号（0~127）
  int  lower_bound;  // 判定下限（us）
  int  upper_bound;  // 判定上限（us）
  bool invert;       // 是否取反
} btn_config;

/*
 * 把辅助通道（开关）映射为手柄按键。
 * 默认：CH5~CH12 -> 按键 0~7，
 * 三段开关拨到 HIGH 一侧时按键按下。
 */
#define NUM_BUTTONS 8
btn_config btn_map[NUM_BUTTONS] = {
  { 5,  0, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, false },  // Aux1 -> 按键 0
  { 6,  1, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, false },  // Aux2 -> 按键 1
  { 7,  2, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, false },  // Aux3 -> 按键 2
  { 8,  3, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, false },  // Aux4 -> 按键 3
  { 9,  4, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, false },  // Aux5 -> 按键 4
  { 10, 5, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, false },  // Aux6 -> 按键 5
  { 11, 6, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, false },  // Aux7 -> 按键 6
  { 12, 7, CHANNEL_AUX_SW_MID, CHANNEL_AUX_SW_HIGH, true  },  // Aux8 -> 按键 7（取反示例）
};

/*
 * 通道含义参考（AETR 顺序，实际以遥控器“通道映射”为准）：
 *   CH1  - A (Aileron / 副翼 / Roll)
 *   CH2  - E (Elevator / 升降 / Pitch)
 *   CH3  - T (Throttle / 油门)
 *   CH4  - R (Rudder   / 方向 / Yaw)
 *   CH5  - Aux1
 *   CH6  - Aux2
 *   ...
 *   CH12 - Aux8
 *   CH13~14 - 保留
 *   CH15 - LQ   (链路质量)
 *   CH16 - RSSI (信号强度)
 */

#endif  // CALIBRATION_H
