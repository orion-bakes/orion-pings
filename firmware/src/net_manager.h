#pragma once
/* net_manager.h —— 网络双模式（P25-1 / F9）
 * 有保存的路由器凭据 → 先试 STA 连家里 Wi-Fi（15 秒超时）；
 * 失败或无凭据 → 回退 AP 热点模式（CyberReef-Setup）。
 * 网页 /api/wifi 可保存新凭据（保存后设备重启生效）。
 */
#include <Arduino.h>

enum NetMode : uint8_t { NET_AP = 0, NET_STA };

bool    netBegin(void);    // 按上述策略联网，返回是否 STA 成功
NetMode netMode(void);
String  netIP(void);       // 当前模式的 IP 字符串
