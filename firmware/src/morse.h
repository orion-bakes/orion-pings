#pragma once
/* morse.h —— 摩斯心跳背光（P25-5 / F13）
 * 空闲时背光按情话的摩斯电码节奏轻微呼吸（亮度 ±14 以内，不抢戏）。
 * 情话与 SPEC F6 的丝印内容呼应：板上有字，光里有码。
 */
#include <Arduino.h>

void   morseConfigure(const char* msg);  // 设置情话（A-Z 0-9 空格，其他字符跳过）
void   morseTick(bool idle);             // idle = 最近 10 秒无手势且未熄屏
int8_t morseOffset(void);                // 当前背光微调量（主循环叠加到 duty 上）
