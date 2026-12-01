#pragma once
/* sensors.h —— 传感器模块接口（触摸 P1-7 / 光敏 P1-8）
 * Phase 1 只提供"原始读数"；基线与手势算法在 Phase 2 加入。
 */
#include <Arduino.h>

bool     initSensors(void);   // 传感器初始化（ADC 分辨率等）
uint16_t readTouchRaw(void);  // 原始触摸值：越小越可能是"没碰"，实测后记录到 docs/pinout.md
uint16_t readLightRaw(void);  // 原始光照值：0~4095，越大越亮
