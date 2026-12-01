#pragma once
/* jellyfish.h —— 深海休眠模式的荧光水母（P2-10）
 * 只在深海模式激活时出现：伞体收缩上浮 + 触须摆动。
 */
#include <Arduino.h>

void jellyfishInit(void);
void jellyfishSetActive(bool on);   // 深海模式进入/退出时调用
void jellyfishTick(void);           // 每帧调用（未激活时直接返回）
