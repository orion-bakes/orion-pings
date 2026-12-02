/* net_manager.cpp —— 网络双模式实现（P25-1 / F9） */
#include "net_manager.h"
#include <WiFi.h>
#include "settings.h"
#include "config.h"

static NetMode s_mode = NET_AP;

bool netBegin(void) {
  bool staOk = false;
  if (g_cfg.wifiSsid[0] != '\0') {
    WiFi.mode(WIFI_STA);
    WiFi.begin(g_cfg.wifiSsid, g_cfg.wifiPass);
    WiFi.setAutoReconnect(true);        // 断线自动重连
    Serial.printf("[NET ] STA connecting to %s ", g_cfg.wifiSsid);
    for (int i = 0; i < CYBER_NET_STA_TIMEOUT_MS / 250 && WiFi.status() != WL_CONNECTED; i++) {
      delay(250);
      Serial.print(".");
    }
    staOk = (WiFi.status() == WL_CONNECTED);
    Serial.println(staOk ? " ok" : " fail");
  }
  if (staOk) {
    s_mode = NET_STA;
    Serial.printf("[NET ] STA ok  IP=%s\n", WiFi.localIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP);                 // 回退热点，保证离线也能控制
    WiFi.softAP(CYBER_WIFI_SSID, CYBER_WIFI_PASS);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
    s_mode = NET_AP;
    Serial.printf("[NET ] AP fallback  IP=%s\n", WiFi.softAPIP().toString().c_str());
  }
  return s_mode == NET_STA;
}

NetMode netMode(void) { return s_mode; }

String netIP(void) {
  return (s_mode == NET_STA) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
}
