/* web_portal.cpp —— 网页控制端最小骨架（P1-9）
 * 设备自己开 Wi-Fi 热点，浏览器访问 http://192.168.4.1/ 返回状态 JSON。
 */
#include <WiFi.h>
#include <WebServer.h>
#include "web_portal.h"
#include "config.h"
#include "sensors.h"

static WebServer s_server(CYBER_WEB_PORT);

// 手工拼 JSON，不引入额外库（AGENTS.md 规范 10：依赖最小化）
static String buildStatusJson(void) {
  char buf[256];
  snprintf(buf, sizeof(buf),
           "{\"device\":\"CyberReef\","
           "\"uptime_s\":%lu,"
           "\"touch_raw\":%u,"
           "\"light_raw\":%u,"
           "\"free_heap\":%lu,"
           "\"ap_ssid\":\"%s\"}",
           (unsigned long)(millis() / 1000),
           (unsigned)readTouchRaw(),
           (unsigned)readLightRaw(),
           (unsigned long)ESP.getFreeHeap(),
           CYBER_WIFI_SSID);
  return String(buf);
}

static void handleStatus(void) {
  s_server.send(200, "application/json", buildStatusJson());
}

bool webPortalBegin(void) {
  WiFi.mode(WIFI_AP);   // 纯热点模式，不连家里路由器
  bool ok = WiFi.softAP(CYBER_WIFI_SSID, CYBER_WIFI_PASS);
  s_server.on("/",       handleStatus);
  s_server.on("/status", handleStatus);
  s_server.begin();
  String ip = WiFi.softAPIP().toString();
  Serial.printf("[WEB ] AP=%s  http://%s/  %s\n",
                CYBER_WIFI_SSID, ip.c_str(), ok ? "ok" : "FAILED");
  return ok;
}

void webPortalHandle(void) {
  s_server.handleClient();
}
