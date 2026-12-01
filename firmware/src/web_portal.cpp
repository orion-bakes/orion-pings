/* web_portal.cpp —— 网页控制端（P2-11）
 * 控制页：深色霓虹单页（存固件里，零外部依赖，手机友好）；
 * API：皮肤/色调切换、亮度、烟花演示、彩蛋、状态查询。
 */
#include <WiFi.h>
#include <WebServer.h>
#include "web_portal.h"
#include "config.h"
#include "sensors.h"
#include "palettes.h"
#include "fireworks.h"
#include "bubbles.h"
#include "light_mode.h"

static WebServer s_server(CYBER_WEB_PORT);

// —— 控制页（PROGMEM，省 RAM）——
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CyberReef</title><style>
body{background:#0a0a14;color:#cfcfff;font-family:sans-serif;text-align:center;margin:0;padding:16px}
h1{color:#00ffaa;text-shadow:0 0 12px #00ffaa88}
#st{background:#12122a;border-radius:8px;padding:10px;margin:8px auto;max-width:360px;font-size:14px;line-height:1.7}
button{background:#161640;color:#00ffaa;border:1px solid #00ffaa;border-radius:8px;
padding:10px 14px;margin:4px;font-size:15px}
button:active{background:#00ffaa;color:#001a10}
input[type=range]{width:80%;margin:10px 0}
</style></head><body>
<h1>🐠 CyberReef</h1>
<div id="st">connecting...</div>
<button onclick="go('/api/skin')">🎨 换皮肤</button>
<button onclick="go('/api/tone')">🌊 换色调</button><br>
<button onclick="go('/api/firework')">🎆 烟花</button>
<button onclick="go('/api/easter')">💜 彩蛋</button><br>
<input type="range" id="br" min="20" max="255" onchange="setBr(this.value)">
<div>💡 背光亮度</div>
<script>
function refresh(){fetch('/status').then(r=>r.json()).then(j=>{
 st.innerHTML='模式：'+(j.mode=='day'?'☀️ 日间':'🌙 深海休眠')+'<br>'+
 '皮肤 '+j.skin+' / 色调 '+j.tone+' / 亮度 '+j.brightness+'<br>'+
 '触摸 '+j.touch_raw+'　光照 '+j.light_raw+'<br>运行 '+j.uptime_s+' 秒'})}
function go(u){fetch(u).then(r=>r.json()).then(refresh)}
function setBr(v){fetch('/api/brightness?v='+v).then(r=>r.json()).then(refresh)}
setInterval(refresh,2000);refresh();
</script></body></html>
)rawliteral";

static String buildStatusJson(void) {
  char buf[320];
  snprintf(buf, sizeof(buf),
           "{\"device\":\"CyberReef\","
           "\"uptime_s\":%lu,"
           "\"touch_raw\":%u,"
           "\"light_raw\":%u,"
           "\"free_heap\":%lu,"
           "\"ap_ssid\":\"%s\","
           "\"skin\":%u,"
           "\"tone\":%u,"
           "\"mode\":\"%s\","
           "\"brightness\":%u}",
           (unsigned long)(millis() / 1000),
           (unsigned)readTouchRaw(),
           (unsigned)readLightRaw(),
           (unsigned long)ESP.getFreeHeap(),
           CYBER_WIFI_SSID,
           (unsigned)palSkinIndex(),
           (unsigned)palToneIndex(),
           (lightModeCurrent() == LIGHT_DAY) ? "day" : "night",
           (unsigned)lightModeDuty());
  return String(buf);
}

static void handleRoot(void) {
  s_server.send_P(200, "text/html", INDEX_HTML);
}

static void handleStatus(void) {
  s_server.send(200, "application/json", buildStatusJson());
}

static void handleSkin(void) {
  if (s_server.hasArg("i")) palettesSetSkin((uint8_t)s_server.arg("i").toInt());
  else palettesAdvanceSkin();                       // 不带参数 = 循环下一套
  handleStatus();
}

static void handleTone(void) {
  if (s_server.hasArg("i")) palettesSetTone((uint8_t)s_server.arg("i").toInt());
  else palettesAdvanceTone();
  handleStatus();
}

static void handleBrightness(void) {
  if (s_server.hasArg("v")) {
    int v = s_server.arg("v").toInt();
    if (v < 20) v = 20;                             // 别让用户把屏幕全关了找不到
    if (v > 255) v = 255;
    lightModeSetBrightness((uint8_t)v);
  }
  handleStatus();
}

static void handleFirework(void) {
  fireworksBurstRandom();
  handleStatus();
}

static void handleEaster(void) {
  fireworksBurstRandom();                           // 彩蛋 = 烟花 + 气泡流
  bubblesStartStream(CYBER_BUBBLE_STREAM_MS);
  handleStatus();
}

bool webPortalBegin(void) {
  WiFi.mode(WIFI_AP);                               // 纯热点模式
  bool ok = WiFi.softAP(CYBER_WIFI_SSID, CYBER_WIFI_PASS);
  s_server.on("/",               HTTP_GET, handleRoot);
  s_server.on("/status",         HTTP_GET, handleStatus);
  s_server.on("/api/skin",       HTTP_GET, handleSkin);
  s_server.on("/api/tone",       HTTP_GET, handleTone);
  s_server.on("/api/brightness", HTTP_GET, handleBrightness);
  s_server.on("/api/firework",   HTTP_GET, handleFirework);
  s_server.on("/api/easter",     HTTP_GET, handleEaster);
  s_server.begin();
  String ip = WiFi.softAPIP().toString();
  Serial.printf("[WEB ] AP=%s  http://%s/  %s\n",
                CYBER_WIFI_SSID, ip.c_str(), ok ? "ok" : "FAILED");
  return ok;
}

void webPortalHandle(void) {
  s_server.handleClient();
}
