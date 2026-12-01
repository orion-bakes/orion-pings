#pragma once
/* touch_gestures.h —— 触摸基线自适应（P2-3）+ 三段式手势状态机（P2-4）
 * 硬件只有一个心形焊盘（GPIO1/TOUCH1），没有坐标，只有"按没按"。
 */
#include <Arduino.h>

// —— P2-3：动态环境基线 ——
void     touchBaseInit(void);
void     touchBaseTick(void);     // 每帧调用（内部按 2 秒周期节流校准）
bool     touchIsActive(void);     // 此刻是否按下（偏离基线超阈值）
uint16_t touchBaseValue(void);    // 当前基线值（调试打印用）

// —— P2-4：手势状态机 ——
enum GestureEvent : uint8_t {
  GESTURE_NONE = 0,
  GESTURE_SHORT,      // 短按
  GESTURE_DOUBLE,     // 双击
  GESTURE_LONG,       // 长按约 1 秒
};

void gesturesInit(void);            // 初始化（内部调用 touchBaseInit）
void gesturesTick(void);            // 每帧调用（内部调用 touchBaseTick）
GestureEvent gesturesPoll(void);    // 取走一个事件（GESTURE_NONE = 无）
