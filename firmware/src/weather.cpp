/* weather.cpp —— 现实天气联动实现（P25-4 / F12）
 * 数据：open-meteo current=weather_code（HTTP GET，约 1KB）；
 * 视觉：雨 = 下落短线；晴 = 两道随时间轻摆的斜光柱；阴 = 全屏灰霾罩。
 * 注：HTTPS 用 setInsecure() 跳过证书校验（玩具项目可接受，
 * 且 open-meteo 响应不涉及隐私）。
 */
#include "weather.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "settings.h"
#include "net_manager.h"
#include "light_mode.h"
#include "config.h"
#include "display.h"
#include "palettes.h"

static WeatherKind s_now = W_UNKNOWN;
static uint32_t s_lastFetch = 0;

struct RainDrop { float x, y, spd; bool alive; };
static RainDrop s_rain[18];

void weatherBegin(void) {
  for (auto &r : s_rain) r.alive = false;
  s_lastFetch = millis() - CYBER_WEATHER_REFRESH_MS + 8000;  // 开机 8 秒后先拉一次
}

static void fetchNow(void) {
  if (netMode() != NET_STA || g_cfg.geoLat == 0.0f) return;
  char url[192];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=weather_code",
           g_cfg.geoLat, g_cfg.geoLon);
  WiFiClientSecure sec;
  sec.setInsecure();
  HTTPClient http;
  if (!http.begin(sec, url)) return;
  http.setTimeout(8000);
  int code = http.GET();
  if (code == 200) {
    String body = http.getString();
    int idx = body.indexOf("\"weather_code\":");
    if (idx >= 0) {
      int wc = body.substring(idx + 15).toInt();
      if (wc == 0)                     s_now = W_CLEAR;
      else if (wc <= 48)               s_now = W_CLOUDY;   // 1~3 少云、45/48 雾
      else                             s_now = W_RAIN;     // 51+ 雨/雪/雷
      Serial.printf("[WX ] weather_code=%d -> kind=%u\n", wc, (unsigned)s_now);
    }
  } else {
    Serial.printf("[WX ] fetch http %d\n", code);
  }
  http.end();
  s_lastFetch = millis();
}

void weatherTick(void) {
  if (millis() - s_lastFetch < CYBER_WEATHER_REFRESH_MS) return;
  fetchNow();
}

WeatherKind weatherNow(void) { return s_now; }

void weatherForceRefresh(void) {
  s_lastFetch = millis() - CYBER_WEATHER_REFRESH_MS;   // 下次 tick 立即拉取
}

void weatherTickDraw(void) {
  if (s_now == W_UNKNOWN || lightModeSleeping()) return;
  if (s_now == W_RAIN) {
    // 雨滴：顶部随机生成，斜落到底部消失
    for (auto &r : s_rain) {
      if (!r.alive) {
        if (random(0, 15) == 0) {
          r.alive = true;
          r.x = random(0, CYBER_TFT_WIDTH);
          r.y = random(-40, 0);
          r.spd = 4.0f + random(0, 30) / 10.0f;
        }
        continue;
      }
      r.y += r.spd;
      r.x += 0.6f;   // 带点风
      if (r.y > CYBER_TFT_HEIGHT - 30) { r.alive = false; continue; }
      canvas.drawFastVLine((int16_t)r.x, (int16_t)r.y, 6, palScale(0xFFFF, 110));
    }
  } else if (s_now == W_CLEAR) {
    // 晴：两道缓缓摆动的斜光柱
    float sway = sinf(millis() * 0.0002f) * 12.0f;
    for (uint8_t b = 0; b < 2; b++) {
      float x0 = 60 + b * 90 + sway;
      for (uint8_t i = 0; i < 8; i++) {
        canvas.drawLine((int16_t)(x0 + i * 7), 0,
                        (int16_t)(x0 + i * 7 - 46), CYBER_TFT_HEIGHT,
                        palScale(palGlow(), 22));
      }
    }
  } else {
    // 阴：全屏灰霾罩（RGB565 灰 = 0x8410）
    canvas.fillRect(0, 0, CYBER_TFT_WIDTH, CYBER_TFT_HEIGHT, palScale(0x8410, 30));
  }
}
