#pragma once
/* clock_sync.h —— NTP 真时钟（P25-8 / F16）
 * 仅 STA 模式下有效；光敏传感器失效时，作息兜底全靠它。
 */
#include <Arduino.h>

void     clockSyncBegin(void);   // 联网后调用一次：配置时区与国内 NTP 服务器
void     clockTick(void);        // 主循环低频调用：刷新时间有效性
bool     clockIsValid(void);     // 已从 NTP 拿到真实时间？
uint16_t clockMinutesOfDay(void); // 当天第几分钟（0~1439），无效时返回 720（正午）
