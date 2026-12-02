#pragma once
/* bubbles.h —— 水底发光气泡（P2-8）
 * 两种来源：长按彩蛋的"气泡流" + 常驻的低频氛围泡。
 */
#include <Arduino.h>

void bubblesInit(void);
void bubblesStartStream(uint16_t durationMs);  // 长按触发：底部持续冒泡
void bubblesAmbientSpawn(void);                // 氛围泡：主循环低频调用
void bubblesTick(void);                        // 每帧：更新 + 画进 canvas
void bubblesSpawnAt(int16_t x);                // 指定位置冒一个泡（P25-3 气泡石用）
