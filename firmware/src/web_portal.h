#pragma once
/* web_portal.h —— 网页控制端模块接口（P1-9）
 * Phase 1 只做"能连上、能看到状态"；好看的页面和控件 P2-11 再做。
 */
#include <Arduino.h>

bool webPortalBegin(void);   // 开 Wi-Fi 热点 + 启动 HTTP 服务
void webPortalHandle(void);  // 主循环持续调用，响应浏览器请求
