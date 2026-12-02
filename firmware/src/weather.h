#pragma once
/* weather.h —— 现实天气联动水体（P25-4 / F12）
 * open-meteo 免费接口（无需密钥），每 30 分钟拉一次；
 * 现实下雨 → 屏幕雨点，晴天 → 斜光柱，阴天 → 灰霾罩。
 */
#include <Arduino.h>

enum WeatherKind : uint8_t {
  W_UNKNOWN = 0,
  W_CLEAR,     // 晴
  W_CLOUDY,    // 阴/雾
  W_RAIN,      // 雨/雪/雷
};

void        weatherBegin(void);
void        weatherTick(void);      // 低频：定时拉取天气（需 STA + 已配置坐标）
void        weatherTickDraw(void);  // 每帧：画天气视觉层（雨/光柱/灰霾）
void        weatherForceRefresh(void); // 拉取节拍归零（改坐标后立即刷新）
WeatherKind weatherNow(void);
