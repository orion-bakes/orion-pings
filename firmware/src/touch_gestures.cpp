/* touch_gestures.cpp —— 触摸基线自适应实现（P2-3）
 * 思路：维护一个"环境基准值"touchRead 读数的缓慢平均。
 * - 每 2 秒校准一次，但只在最近 3 秒没被摸过时才更新
 *   （防止把"一直按着"学进基准里）；
 * - 实际读数偏离基准超过阈值 = 判定按下。
 * 这套机制天然抗温漂与浮地干扰（AGENTS.md / SPEC F2）。
 */
#include "touch_gestures.h"
#include "config.h"
#include "sensors.h"

static uint16_t s_base = 0;             // 动态基线
static uint32_t s_lastCalMs = 0;        // 上次校准时刻
static uint32_t s_lastPressMs = 0;      // 最近一次检测到按下的时刻

void touchBaseInit(void) {
  // 开机连采 16 次取平均，作为初始基线
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += readTouchRaw();
    delay(20);
  }
  s_base = sum / 16;
  s_lastCalMs = millis();
}

void touchBaseTick(void) {
  if (touchIsActive()) {
    s_lastPressMs = millis();           // 记录"刚刚有人摸"
  }
  if (millis() - s_lastCalMs >= CYBER_TOUCH_BASELINE_MS) {
    s_lastCalMs = millis();
    if (millis() - s_lastPressMs > 3000) {
      uint16_t raw = readTouchRaw();
      s_base = (s_base * 3 + raw) / 4;  // 缓慢 EMA 跟踪环境变化
    }
  }
}

bool touchIsActive(void) {
  uint16_t raw = readTouchRaw();
  uint16_t d = (raw > s_base) ? (raw - s_base) : (s_base - raw);
  return d > CYBER_TOUCH_DELTA_MIN;
}

uint16_t touchBaseValue(void) { return s_base; }

// ==================== P2-4：三段式手势状态机 ====================
// 判定规则：
//   按下后 0.3 秒内抬起            → 候选短按（等 0.4 秒看有没有第二下）
//   等待期内再来一次按下           → 双击（第二次按下瞬间判定）
//   等待期超时没有第二下           → 确认短按
//   按住满 1 秒                    → 长按（立即触发，抬起不再补判）
static uint32_t s_pressStart = 0;          // 本次按下的起始时刻
static bool     s_pressed = false;         // 当前按着？
static bool     s_longFired = false;       // 本次按压已触发过长按
static bool     s_waitingDouble = false;   // 短按后正在等第二下？
static uint32_t s_shortDoneMs = 0;         // 候选短按的抬起时刻
static GestureEvent s_event = GESTURE_NONE;

void gesturesInit(void) {
  touchBaseInit();
}

void gesturesTick(void) {
  touchBaseTick();
  bool active = touchIsActive();
  uint32_t now = millis();

  if (active && !s_pressed) {               // 按下沿
    s_pressed = true;
    if (s_waitingDouble && now - s_shortDoneMs <= CYBER_GESTURE_DOUBLE_MS) {
      s_event = GESTURE_DOUBLE;             // 第二次按下 → 双击成立
      s_waitingDouble = false;
      s_longFired = true;                   // 这次按压结束不再产生短/长按
    }
    s_pressStart = now;
    s_longFired = false;
  }

  if (s_pressed) {
    if (active && !s_longFired &&
        now - s_pressStart >= CYBER_GESTURE_LONG_MS) {
      s_event = GESTURE_LONG;               // 按住满 1 秒 → 长按
      s_longFired = true;
    }
    if (!active) {                          // 抬起沿
      s_pressed = false;
      uint32_t dur = now - s_pressStart;
      if (!s_longFired && dur < CYBER_GESTURE_SHORT_MS) {
        s_waitingDouble = true;             // 候选短按，进入双击等待窗口
        s_shortDoneMs = now;
      }
      // 0.3s ~ 1s 之间的"不上不下"按压：忽略，避免误触发
    }
  }

  // 双击等待窗口超时 → 确认为短按
  if (s_waitingDouble && now - s_shortDoneMs > CYBER_GESTURE_DOUBLE_MS) {
    s_event = GESTURE_SHORT;
    s_waitingDouble = false;
  }
}

GestureEvent gesturesPoll(void) {
  GestureEvent e = s_event;
  s_event = GESTURE_NONE;
  return e;
}
