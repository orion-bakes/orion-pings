#pragma once
/* fireworks.h —— 像素烟花粒子引擎（P2-7）
 * 长按彩蛋（P2-8）与网页"烟花演示"（P2-11）都调用它。
 */
#include <Arduino.h>

void fireworksInit(void);
void fireworksBurstAt(int16_t cx, int16_t cy);   // 在指定点放一朵
void fireworksBurstRandom(void);                 // 随机位置放一朵
void fireworksTick(void);                        // 每帧：更新粒子 + 画进 canvas
bool fireworksBusy(void);                        // 还有活的粒子？
