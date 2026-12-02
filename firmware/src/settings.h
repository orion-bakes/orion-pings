#pragma once
/* settings.h —— 全量配置 NVS 持久化（P25-7 / F15）
 * 结构体整块存 NVS（带魔数校验，改结构自动回默认值）。
 * 策略：每次改动立即 settingsSave()（毫秒级写入）——
 * 断电/死机最多丢"最后一次改动"，鱼的记忆不丢。
 */
#include <Arduino.h>

struct CyberSettings {
  uint32_t magic;            // 合法性标记
  uint8_t  skin;             // 皮肤下标
  uint8_t  tone;             // 色调下标
  uint8_t  brightness;       // 手动亮度 0~255
  uint16_t touchDelta;       // 触摸判定阈值（P25-6 校准写入）
  char    wifiSsid[33];      // STA 路由器名（P25-1，空 = 仅 AP）
  char    wifiPass[65];      // STA 密码
  uint8_t  sleepEn;          // 就寝熄屏开关（P25-11）
  uint16_t sleepStartMin;    // 就寝开始（当天第几分钟）
  uint16_t sleepEndMin;      // 起床（分钟）
  char    morseMsg[33];      // 摩斯情话（P25-5）
  float   geoLat;            // 天气定位纬度（P25-4，0 = 未配置）
  float   geoLon;            // 经度
};

extern CyberSettings g_cfg;

void settingsBegin(void);   // 开机加载（无存档/版本不符 → 默认值）
void settingsSave(void);    // 全量保存（改完任何配置后调用）
