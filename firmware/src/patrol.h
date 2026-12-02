#pragma once
/* patrol.h —— 防残影像素巡游（P25-9 / F17）
 * 提供一个 -4~+4 像素、约 2 分钟周期的缓慢漂移量，
 * 景观层用它拖动静态元素整体移动，防止固定画面残影。
 */
#include <Arduino.h>

void  patrolTick(void);      // 每帧调用
float patrolOffsetX(void);   // 当前漂移量（像素）
