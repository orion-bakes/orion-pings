/* health.cpp —— 看门狗与黑匣子实现（P25-10 / F18）
 * 看门狗：重新配置 Task Watchdog（10 秒），把 loopTask 订阅进去，
 * 主循环每轮 esp_task_wdt_reset() 喂狗；卡死 → panic → 自动重启。
 * 黑匣子：esp_reset_reason() 在开机瞬间读出"上一次为什么重启"。
 */
#include "health.h"
#include "config.h"
#include <Preferences.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

static uint16_t s_reboots = 0;
static char s_reason[16] = "UNKNOWN";

static const char* reasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "POWER-ON";
    case ESP_RST_SW:        return "SW-RESTART";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT-WDT";
    case ESP_RST_TASK_WDT:  return "TASK-WDT";
    case ESP_RST_WDT:       return "OTHER-WDT";
    case ESP_RST_BROWNOUT:  return "BROWNOUT";
    default:                return "OTHER";
  }
}

void healthBoot(void) {
  strcpy(s_reason, reasonName(esp_reset_reason()));
  Preferences p;
  p.begin("health", false);
  s_reboots = p.getUShort("rb", 0) + 1;
  p.putUShort("rb", s_reboots);
  p.putString("why", s_reason);
  p.end();
}

void healthEnableWDT(void) {
  esp_task_wdt_config_t cfg;
  cfg.timeout_ms = CYBER_WDT_TIMEOUT_MS;
  cfg.idle_core_mask = 0;        // 不订阅 idle 任务（我们只盯主循环）
  cfg.trigger_panic = true;      // 超时 → panic → 自动重启（自愈）
  if (esp_task_wdt_init(&cfg) != ESP_OK) {
    esp_task_wdt_reconfigure(&cfg);   // 已被 Arduino 初始化过 → 改配置
  }
  esp_task_wdt_add(NULL);        // NULL = 当前任务（loopTask）
}

void healthFeed(void) {
  esp_task_wdt_reset();
}

uint16_t healthReboots(void) { return s_reboots; }
const char* healthResetReason(void) { return s_reason; }
