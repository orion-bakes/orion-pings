/* settings.cpp —— NVS 持久化实现（P25-7 / F15）
 * 用 Preferences（NVS 封装）整块读写配置。
 * 注：brownout（电压骤降）是硬件级瞬时复位，来不及跑代码——
 * 所以"抢救"靠的是"改即存"策略 + NVS 掉电不丢的特性。
 */
#include "settings.h"
#include "config.h"
#include <Preferences.h>

#define CFG_MAGIC 0x43594232UL   // "CYB2"

CyberSettings g_cfg;
static Preferences s_prefs;

void settingsDefaults(void) {
  memset(&g_cfg, 0, sizeof(g_cfg));
  g_cfg.magic = CFG_MAGIC;
  g_cfg.skin = 0;
  g_cfg.tone = 0;
  g_cfg.brightness = CYBER_BACKLIGHT_DAY;
  g_cfg.touchDelta = CYBER_TOUCH_DELTA_MIN;
  // wifiSsid 留空 → 仅 AP 模式
  g_cfg.sleepEn = 0;
  g_cfg.sleepStartMin = 23 * 60;   // 23:00
  g_cfg.sleepEndMin   = 7 * 60;    // 07:00
  strcpy(g_cfg.morseMsg, "I LOVE U");  // 占位情话，P3-5 丝印定稿后可在网页改
  g_cfg.geoLat = 0;
  g_cfg.geoLon = 0;
}

void settingsBegin(void) {
  settingsDefaults();
  s_prefs.begin("cyber", true);    // 只读打开
  size_t got = s_prefs.getBytesLength("cfg");
  if (got == sizeof(CyberSettings)) {
    s_prefs.getBytes("cfg", &g_cfg, sizeof(g_cfg));
    if (g_cfg.magic != CFG_MAGIC) {
      settingsDefaults();          // 版本不符 → 回默认值
    }
  }
  s_prefs.end();
}

void settingsSave(void) {
  s_prefs.begin("cyber", false);
  s_prefs.putBytes("cfg", &g_cfg, sizeof(g_cfg));
  s_prefs.end();
}
