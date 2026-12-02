/* patrol.cpp —— 防残影巡游实现（P25-9 / F17）
 * 借鉴 WLED 的 burn-in guard 思路：让"不动的东西"缓慢地动起来。
 * 漂移由正弦驱动：约 125 秒一个来回，肉眼几乎察觉不到，
 * 但足以让 LCD 液晶不长期停留同一状态。
 */
#include "patrol.h"

static float s_ox = 0;

void patrolTick(void) {
  s_ox = sinf(millis() * 0.00005f) * 4.0f;
}

float patrolOffsetX(void) { return s_ox; }
