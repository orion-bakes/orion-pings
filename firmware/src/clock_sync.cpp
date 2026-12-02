/* clock_sync.cpp —— NTP 校时实现（P25-8 / F16）
 * 用国内 NTP 服务器（阿里云优先），时区 CST-8（中国标准时间）。
 */
#include "clock_sync.h"
#include <time.h>
#include "net_manager.h"

static bool s_started = false;
static bool s_valid = false;

void clockSyncBegin(void) {
  if (s_started || netMode() != NET_STA) return;
  s_started = true;
  configTzTime("CST-8", "ntp.aliyun.com", "pool.ntp.org", "time.windows.com");
  Serial.println("[CLK ] NTP configured (CST-8)");
}

void clockTick(void) {
  if (!s_started) return;
  static uint32_t s_lastCheck = 0;
  if (millis() - s_lastCheck < 5000) return;
  s_lastCheck = millis();
  time_t t = time(nullptr);
  struct tm *lt = localtime(&t);
  s_valid = (lt != nullptr) && (lt->tm_year + 1900 >= 2024);   // 拿到真实年份才算有效
}

bool clockIsValid(void) { return s_valid; }

uint16_t clockMinutesOfDay(void) {
  time_t t = time(nullptr);
  struct tm *lt = localtime(&t);
  if (!lt) return 720;   // 无效 → 正午，保证"不误触发熄屏"
  return (uint16_t)(lt->tm_hour * 60 + lt->tm_min);
}
