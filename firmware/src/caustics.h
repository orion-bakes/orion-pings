#pragma once
/* caustics.h —— 水面焦散光斑层（P25-2 / F10）
 * 白天：白色波光；夜间深海模式：自动变荧光色。
 */
#include <Arduino.h>

void causticsInit(void);
void causticsTick(void);   // 每帧：画光斑（背景之后、鱼之前）
