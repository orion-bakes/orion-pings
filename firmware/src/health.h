#pragma once
/* health.h —— 自愈看门狗与黑匣子健康报告（P25-10 / F18）
 * 看门狗：主循环卡死 10 秒 → 自动重启；
 * 黑匣子：开机记录"本次重启原因 + 累计重启次数"到 NVS，
 * 网页 /health 可远程查看"鱼缸是否安好"。
 */
#include <Arduino.h>

void        healthBoot(void);        // 开机调用一次
void        healthEnableWDT(void);   // 主循环启动后调用
void        healthFeed(void);        // 主循环每轮喂狗
uint16_t    healthReboots(void);
const char* healthResetReason(void);
