#ifndef CALIBRATION_H
#define CALIBRATION_H

#include <stdint.h>

/*
 * 通道校准与映射配置
 * =================================
 * ELRS/CRSF 接收机输出的 RC 通道经 CrsfSerial 库换算后，
 * 范围约为 1000 ~ 2000 us（实际端点会因遥控器行程略有出入）。
 *
 * 本文件集中管理全部可调参数：
 *   - axis_map[]：主/附加轴映射（通道 -> 手柄轴）与行程端点；
 *   - btn_map[] ：辅助开关 -> 手柄按键 的判定阈值。
 *
 * 若在 Liftoff 中摇杆打不满或越界，可用串口监视器观察
 * crsf->getChannel(n) 的实际值（见 .ino 的 DEBUG_CHANNELS），把端点改成实测值。
 */

// 手柄轴编号（与 .ino 中 setAxis() 的映射一致）
enum JoyAxis {
  JOY_AXIS_X = 0,  // 左摇杆左右（页面 AXIS0）
  JOY_AXIS_Y,      // 左摇杆上下（AXIS1）
  JOY_AXIS_Z,      // 右摇杆左右（AXIS2）
  JOY_AXIS_RX,     // 右摇杆上下（AXIS3，sliderLeft）
  JOY_AXIS_RY,     // 附加轴 1（AXIS4，sliderRight）
  JOY_AXIS_RZ,     // 附加轴 2（AXIS5，Zrotate）
};

// 手柄摇杆轴的满量程（16 位有符号）
#define JOYSTICK_LOW  (-32767)
#define JOYSTICK_HIGH 32767

typedef struct axis_config {
  uint8_t channel;  // CRSF 通道号（1~16）
  int16_t low_ep;   // 行程下限（us）
  int16_t high_ep;  // 行程上限（us）
  JoyAxis axis;     // 目标手柄轴
} axis_config;

/*
 * 通道 -> 手柄轴 映射表（默认 AETR 直通）
 *   CH1 副翼 Roll     -> X
 *   CH2 升降 Pitch    -> Y
 *   CH3 油门 Throttle -> Z
 *   CH4 方向 Yaw      -> Rx
 *   CH5 Aux1          -> Ry
 *   CH6 Aux2          -> Rz
 * 改通道、轴或端点只需修改这张表。
 */
#define NUM_AXES 6
const axis_config axis_map[NUM_AXES] = {
  {1, 989, 2011, JOY_AXIS_X},   // 副翼 Roll
  {2, 989, 2011, JOY_AXIS_Y},   // 升降 Pitch
  {3, 989, 2011, JOY_AXIS_Z},   // 油门 Throttle
  {4, 989, 2011, JOY_AXIS_RX},  // 方向 Yaw
  {5, 989, 2011, JOY_AXIS_RY},  // Aux1
  {6, 989, 2011, JOY_AXIS_RZ},  // Aux2
};

// 三段开关典型位置（us）
#define CHANNEL_AUX_SW_MID   1510
#define CHANNEL_AUX_SW_HIGH  2011

/*
 * 按键配置结构
 * 当通道值落在 [lower_bound, upper_bound] 区间内（含边界）时，
 * 对应按键输出按下（invert 为 true 时反转）。
 */
typedef struct btn_config {
  uint8_t channel;      // CRSF 通道号（1~16）
  uint8_t id;           // 手柄按键编号（0~31）
  int16_t lower_bound;  // 判定下限（us）
  int16_t upper_bound;  // 判定上限（us）
  bool invert;          // 是否取反
} btn_config;

/*
 * 把辅助通道（开关）映射为手柄按键。
 * 默认：CH5~CH12 -> 按键 0~7，
 * 三段开关拨到 HIGH 一侧时按键按下。
 */
#define NUM_BUTTONS 8
const btn_config btn_map[NUM_BUTTONS] = {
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
