/* web_portal.cpp —— 网页控制端（Phase 2.5 完整版）
 * 控制页：特效按钮 + 网络/校准/睡眠/摩斯/天气定位 + 配置备份恢复；
 * 健康报告独立页 /health（P25-10）。
 * 所有配置改动走 settingsSave()（P25-7 断电记忆）。
 */
#include <WiFi.h>
#include <WebServer.h>
#include "web_portal.h"
#include "config.h"
#include "settings.h"
#include "sensors.h"
#include "palettes.h"
#include "fireworks.h"
#include "bubbles.h"
#include "light_mode.h"
#include "touch_gestures.h"
#include "net_manager.h"
#include "clock_sync.h"
#include "weather.h"
#include "health.h"
#include "morse.h"

static WebServer s_server(CYBER_WEB_PORT);
static uint32_t s_rebootAt = 0;   // >0 = 倒计时重启（先让响应发出去）

// ============ 控制页（PROGMEM）============
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CyberReef</title><style>
body{background:#0a0a14;color:#cfcfff;font-family:sans-serif;text-align:center;margin:0;padding:16px}
h1{color:#00ffaa;text-shadow:0 0 12px #00ffaa88}
#st{background:#12122a;border-radius:8px;padding:10px;margin:8px auto;max-width:400px;font-size:13px;line-height:1.8;text-align:left}
button{background:#161640;color:#00ffaa;border:1px solid #00ffaa;border-radius:8px;padding:8px 12px;margin:3px;font-size:14px}
button:active{background:#00ffaa;color:#001a10}
input{background:#161640;color:#eee;border:1px solid #334;border-radius:6px;padding:6px;margin:2px}
input[type=range]{width:80%;margin:8px 0}
hr{border:none;border-top:1px solid #223;margin:12px 0}
a{color:#00ffaa}
textarea{width:90%;background:#161640;color:#eee;border:1px solid #334;border-radius:6px}
</style></head><body>
<h1>🐠 CyberReef</h1>
<div id="st">connecting...</div>
<button onclick="go('/api/skin')">🎨 换皮肤</button>
<button onclick="go('/api/tone')">🌊 换色调</button>
<button onclick="go('/api/firework')">🎆 烟花</button>
<button onclick="go('/api/easter')">💜 彩蛋</button><br>
<input type="range" id="br" min="20" max="255" onchange="setBr(this.value)">
<div>💡 背光亮度</div>
<hr>
<b>📶 网络（连接家里路由器，重启生效）</b><br>
<input id="ws" placeholder="Wi-Fi 名称" style="width:70%">
<input id="wp" type="password" placeholder="密码" style="width:70%"><br>
<button onclick="saveWifi()">保存并重启</button>
<button onclick="go('/api/calib/start')">🎯 触摸校准(12秒摸3次)</button>
<hr>
<b>🌙 就寝熄屏</b>
<label><input type="checkbox" id="sle"> 启用</label>
<input id="ss" placeholder="23:00" style="width:64px"> →
<input id="se" placeholder="07:00" style="width:64px">
<button onclick="saveSleep()">保存</button>
<hr>
<b>💌 摩斯情话（A-Z/空格，背光会打摩斯码）</b><br>
<input id="mm" placeholder="I LOVE U" style="width:70%">
<button onclick="saveMorse()">保存</button>
<hr>
<b>📍 天气定位（纬度,经度；留空=关闭）</b><br>
<input id="la" placeholder="纬度 30.52" style="width:42%">
<input id="lo" placeholder="经度 114.35" style="width:42%">
<button onclick="saveGeo()">保存</button>
<hr>
<b>🗃️ 配置备份（P25-7）</b><br>
<a href="/api/backup">⬇️ 导出配置</a><br>
<textarea id="rs" rows="3" placeholder="粘贴备份 JSON 后点恢复"></textarea><br>
<button onclick="restore()">⬆️ 恢复</button>
<hr>
<a href="/health">🩺 健康报告（P25-10）</a>
<script>
function refresh(){fetch('/status').then(r=>r.json()).then(j=>{
 var wx=['未知','☀️晴','☁️阴','🌧️雨'][j.weather]||'未知';
 st.innerHTML='网络：'+(j.net=='sta'?'🏠路由器':'📡热点')+'　IP：'+j.ip+'<br>'+
 '模式：'+(j.sleeping?'😴 就寝熄屏':(j.mode=='day'?'☀️ 日间':'🌙 深海休眠'))+
 '　天气：'+wx+'<br>'+
 '皮肤 '+j.skin+' / 色调 '+j.tone+' / 亮度 '+j.brightness+'<br>'+
 '触摸 '+j.touch_raw+'（阈值 '+j.tdelta+'）　光照 '+j.light_raw+'<br>'+
 '时间：'+(j.timeok?'✅已校时':'❌未校时')+'　重启次数：'+j.rb})}
function go(u){fetch(u).then(r=>r.json()).then(refresh)}
function setBr(v){fetch('/api/brightness?v='+v).then(r=>r.json()).then(refresh)}
function enc(s){return encodeURIComponent(s)}
function saveWifi(){if(!ws.value){alert('Wi-Fi 名不能为空');return}
 fetch('/api/wifi?ssid='+enc(ws.value)+'&pass='+enc(wp.value)).then(r=>r.text()).then(t=>{alert(t);setTimeout(function(){location.reload()},3000)})}
function hm(v){var a=v.split(':');return a.length==2?(+a[0])*60+(+a[1]):0}
function saveSleep(){fetch('/api/sleep?en='+(sle.checked?1:0)+'&s='+hm(ss.value)+'&e='+hm(se.value)).then(r=>r.json()).then(refresh)}
function saveMorse(){fetch('/api/morse?msg='+enc(mm.value)).then(r=>r.json()).then(refresh)}
function saveGeo(){fetch('/api/geo?lat='+la.value+'&lon='+lo.value).then(r=>r.json()).then(refresh)}
function restore(){fetch('/api/restore',{method:'POST',body:rs.value}).then(r=>r.text()).then(t=>{alert(t);refresh()})}
setInterval(refresh,2000);refresh();
</script></body></html>
)rawliteral";

// ============ 健康报告页（P25-10）============
static const char HEALTH_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CyberReef Health</title><style>
body{background:#0a0a14;color:#cfcfff;font-family:sans-serif;text-align:center;padding:20px}
table{margin:auto;border-collapse:collapse;color:#eee}
td{border:1px solid #334;padding:8px 14px}
td:first-child{color:#00ffaa}
h1{color:#00ffaa}
a{color:#00ffaa}
</style></head><body>
<h1>🩺 鱼缸健康报告</h1>
<table>
<tr><td>累计重启</td><td id="rb"></td></tr>
<tr><td>上次重启原因</td><td id="why"></td></tr>
<tr><td>本次运行时长</td><td id="up"></td></tr>
<tr><td>网络模式</td><td id="net"></td></tr>
<tr><td>当前 IP</td><td id="ip"></td></tr>
<tr><td>NTP 校时</td><td id="clk"></td></tr>
<tr><td>空闲内存</td><td id="heap"></td></tr>
</table>
<p><a href="/">← 返回控制台</a></p>
<script>
fetch('/status').then(r=>r.json()).then(j=>{
 rb.innerText=j.rb+' 次'; why.innerText=j.why;
 var m=Math.floor(j.uptime_s/60),s=j.uptime_s%60;
 up.innerText=m+' 分 '+s+' 秒';
 net.innerText=j.net=='sta'?'STA(路由器)':'AP(热点)';
 ip.innerText=j.ip; clk.innerText=j.timeok?'✅ 正常':'❌ 未校时';
 heap.innerText=Math.round(j.free_heap/1024)+' KB'})
</script></body></html>
)rawliteral";

// ============ JSON 工具 ============
static String buildStatusJson(void) {
  String s = "{\"device\":\"CyberReef\"";
  s += ",\"uptime_s\":" + String(millis() / 1000);
  s += ",\"touch_raw\":" + String(readTouchRaw());
  s += ",\"light_raw\":" + String(readLightRaw());
  s += ",\"free_heap\":" + String(ESP.getFreeHeap());
  s += ",\"ap_ssid\":\"" + String(CYBER_WIFI_SSID) + "\"";
  s += ",\"skin\":" + String(palSkinIndex());
  s += ",\"tone\":" + String(palToneIndex());
  s += ",\"mode\":\"" + String(lightModeCurrent() == LIGHT_DAY ? "day" : "night") + "\"";
  s += ",\"brightness\":" + String(lightModeDuty());
  s += ",\"net\":\"" + String(netMode() == NET_STA ? "sta" : "ap") + "\"";
  s += ",\"ip\":\"" + netIP() + "\"";
  s += ",\"timeok\":" + String(clockIsValid() ? "true" : "false");
  s += ",\"minutes\":" + String(clockMinutesOfDay());
  s += ",\"weather\":" + String((uint8_t)weatherNow());
  s += ",\"sleeping\":" + String(lightModeSleeping() ? "true" : "false");
  s += ",\"rb\":" + String(healthReboots());
  s += ",\"why\":\"" + String(healthResetReason()) + "\"";
  s += ",\"tdelta\":" + String(touchDeltaValue());
  s += ",\"calib\":" + String(touchCalibRunning() ? 1 : 0);
  s += "}";
  return s;
}

static void handleRoot(void)    { s_server.send_P(200, "text/html", INDEX_HTML); }
static void handleStatus(void)  { s_server.send(200, "application/json", buildStatusJson()); }
static void handleHealthPage(void) { s_server.send_P(200, "text/html", HEALTH_HTML); }

static void handleSkin(void) {
  if (s_server.hasArg("i")) palettesSetSkin((uint8_t)s_server.arg("i").toInt());
  else palettesAdvanceSkin();
  g_cfg.skin = palSkinIndex();          // P25-7 改即存
  settingsSave();
  handleStatus();
}

static void handleTone(void) {
  if (s_server.hasArg("i")) palettesSetTone((uint8_t)s_server.arg("i").toInt());
  else palettesAdvanceTone();
  g_cfg.tone = palToneIndex();
  settingsSave();
  handleStatus();
}

static void handleBrightness(void) {
  if (s_server.hasArg("v")) {
    int v = s_server.arg("v").toInt();
    if (v < 20) v = 20;
    if (v > 255) v = 255;
    lightModeSetBrightness((uint8_t)v);
    g_cfg.brightness = (uint8_t)v;      // P25-7
    settingsSave();
  }
  handleStatus();
}

static void handleFirework(void) { fireworksBurstRandom(); handleStatus(); }

static void handleEaster(void) {
  fireworksBurstRandom();
  bubblesStartStream(CYBER_BUBBLE_STREAM_MS);
  handleStatus();
}

// —— P25-1：保存 STA 凭据（重启生效）——
static void handleWifi(void) {
  if (!s_server.hasArg("ssid") || s_server.arg("ssid").length() == 0) {
    s_server.send(400, "application/json", "{\"error\":\"ssid required\"}");
    return;
  }
  String ssid = s_server.arg("ssid");
  String pass = s_server.hasArg("pass") ? s_server.arg("pass") : String("");
  memset(g_cfg.wifiSsid, 0, sizeof(g_cfg.wifiSsid));
  memset(g_cfg.wifiPass, 0, sizeof(g_cfg.wifiPass));
  strncpy(g_cfg.wifiSsid, ssid.c_str(), sizeof(g_cfg.wifiSsid) - 1);
  strncpy(g_cfg.wifiPass, pass.c_str(), sizeof(g_cfg.wifiPass) - 1);
  settingsSave();
  s_server.send(200, "application/json",
                "{\"ok\":true,\"msg\":\"saved, rebooting...\"}");
  s_rebootAt = millis() + 1500;         // 响应发完再重启
}

// —— P25-4：天气定位 ——
static void handleGeo(void) {
  if (s_server.hasArg("lat") && s_server.hasArg("lon")) {
    g_cfg.geoLat = s_server.arg("lat").toFloat();
    g_cfg.geoLon = s_server.arg("lon").toFloat();
    settingsSave();
    weatherForceRefresh();              // 立即拉一次新坐标的天气
  }
  handleStatus();
}

// —— P25-6：触摸校准 ——
static void handleCalibStart(void) {
  touchCalibStart();
  s_server.send(200, "application/json",
                "{\"ok\":true,\"msg\":\"touch 3 times in 12s\"}");
}

// —— P25-11：就寝熄屏（参数：en / s / e，分钟）——
static void handleSleep(void) {
  if (s_server.hasArg("en")) g_cfg.sleepEn = (uint8_t)s_server.arg("en").toInt();
  if (s_server.hasArg("s"))  g_cfg.sleepStartMin = (uint16_t)s_server.arg("s").toInt();
  if (s_server.hasArg("e"))  g_cfg.sleepEndMin = (uint16_t)s_server.arg("e").toInt();
  settingsSave();
  lightModeConfigureSleep(g_cfg.sleepEn, g_cfg.sleepStartMin, g_cfg.sleepEndMin);
  handleStatus();
}

// —— P25-5：摩斯情话 ——
static void handleMorse(void) {
  if (s_server.hasArg("msg")) {
    String m = s_server.arg("msg");
    memset(g_cfg.morseMsg, 0, sizeof(g_cfg.morseMsg));
    strncpy(g_cfg.morseMsg, m.c_str(), sizeof(g_cfg.morseMsg) - 1);
    settingsSave();
    morseConfigure(g_cfg.morseMsg);
  }
  handleStatus();
}

// —— P25-7：配置备份 / 恢复 ——
static String buildBackupJson(void) {
  String s = "{";
  s += "\"skin\":" + String(g_cfg.skin);
  s += ",\"tone\":" + String(g_cfg.tone);
  s += ",\"brightness\":" + String(g_cfg.brightness);
  s += ",\"touchDelta\":" + String(g_cfg.touchDelta);
  s += ",\"wifiSsid\":\"" + String(g_cfg.wifiSsid) + "\"";
  s += ",\"wifiPass\":\"" + String(g_cfg.wifiPass) + "\"";
  s += ",\"sleepEn\":" + String(g_cfg.sleepEn);
  s += ",\"sleepStartMin\":" + String(g_cfg.sleepStartMin);
  s += ",\"sleepEndMin\":" + String(g_cfg.sleepEndMin);
  s += ",\"morseMsg\":\"" + String(g_cfg.morseMsg) + "\"";
  s += ",\"geoLat\":" + String(g_cfg.geoLat, 4);
  s += ",\"geoLon\":" + String(g_cfg.geoLon, 4);
  s += "}";
  return s;
}

static void handleBackup(void) {
  s_server.send(200, "application/json", buildBackupJson());
}

// 极简 JSON 取值（备份文件是我们自己生成的，格式固定）
static long jsonNum(const String& body, const char* key) {
  String k = String("\"") + key + "\":";
  int i = body.indexOf(k);
  if (i < 0) return -1;
  return body.substring(i + k.length()).toInt();
}
static String jsonStr(const String& body, const char* key) {
  String k = String("\"") + key + "\":\"";
  int i = body.indexOf(k);
  if (i < 0) return "";
  int s = i + k.length();
  int e = body.indexOf('"', s);
  if (e < 0) return "";
  return body.substring(s, e);
}

static void handleRestore(void) {
  String body = s_server.arg("plain");
  if (body.length() == 0) {
    s_server.send(400, "application/json", "{\"error\":\"empty body\"}");
    return;
  }
  long v;
  bool needReboot = false;
  if ((v = jsonNum(body, "skin")) >= 0)        { g_cfg.skin = (uint8_t)v; palettesSetSkin((uint8_t)v); }
  if ((v = jsonNum(body, "tone")) >= 0)        { g_cfg.tone = (uint8_t)v; palettesSetTone((uint8_t)v); }
  if ((v = jsonNum(body, "brightness")) >= 0)  { g_cfg.brightness = (uint8_t)v; lightModeSetBrightness((uint8_t)v); }
  if ((v = jsonNum(body, "touchDelta")) >= 0)  { g_cfg.touchDelta = (uint16_t)v; touchSetDelta((uint16_t)v); }
  if ((v = jsonNum(body, "sleepEn")) >= 0)     g_cfg.sleepEn = (uint8_t)v;
  if ((v = jsonNum(body, "sleepStartMin")) >= 0) g_cfg.sleepStartMin = (uint16_t)v;
  if ((v = jsonNum(body, "sleepEndMin")) >= 0)   g_cfg.sleepEndMin = (uint16_t)v;
  String m = jsonStr(body, "morseMsg");
  if (m.length()) {
    memset(g_cfg.morseMsg, 0, sizeof(g_cfg.morseMsg));
    strncpy(g_cfg.morseMsg, m.c_str(), sizeof(g_cfg.morseMsg) - 1);
    morseConfigure(g_cfg.morseMsg);
  }
  String ssid = jsonStr(body, "wifiSsid");
  if (ssid.length()) {
    String pass = jsonStr(body, "wifiPass");
    memset(g_cfg.wifiSsid, 0, sizeof(g_cfg.wifiSsid));
    memset(g_cfg.wifiPass, 0, sizeof(g_cfg.wifiPass));
    strncpy(g_cfg.wifiSsid, ssid.c_str(), sizeof(g_cfg.wifiSsid) - 1);
    strncpy(g_cfg.wifiPass, pass.c_str(), sizeof(g_cfg.wifiPass) - 1);
    needReboot = true;
  }
  if ((v = jsonNum(body, "geoLat")) >= 0) g_cfg.geoLat = (float)atof(body.substring(body.indexOf("\"geoLat\":") + 9).c_str());
  if ((v = jsonNum(body, "geoLon")) >= 0) g_cfg.geoLon = (float)atof(body.substring(body.indexOf("\"geoLon\":") + 9).c_str());
  settingsSave();
  if (needReboot) {
    s_server.send(200, "application/json", "{\"ok\":true,\"msg\":\"restored, rebooting\"}");
    s_rebootAt = millis() + 1500;
  } else {
    s_server.send(200, "application/json", "{\"ok\":true,\"msg\":\"restored\"}");
  }
}

bool webPortalBegin(void) {
  s_server.on("/",               HTTP_GET, handleRoot);
  s_server.on("/status",         HTTP_GET, handleStatus);
  s_server.on("/api/skin",       HTTP_GET, handleSkin);
  s_server.on("/api/tone",       HTTP_GET, handleTone);
  s_server.on("/api/brightness", HTTP_GET, handleBrightness);
  s_server.on("/api/firework",   HTTP_GET, handleFirework);
  s_server.on("/api/easter",     HTTP_GET, handleEaster);
  s_server.on("/api/wifi",       HTTP_GET, handleWifi);
  s_server.on("/api/geo",        HTTP_GET, handleGeo);
  s_server.on("/api/calib/start",  HTTP_GET, handleCalibStart);
  s_server.on("/api/sleep",      HTTP_GET, handleSleep);
  s_server.on("/api/morse",      HTTP_GET, handleMorse);
  s_server.on("/api/backup",     HTTP_GET, handleBackup);
  s_server.on("/api/restore",    HTTP_POST, handleRestore);
  s_server.on("/health",         HTTP_GET, handleHealthPage);
  s_server.begin();
  Serial.printf("[WEB ] mode=%s  http://%s/  http://%s/health\n",
                netMode() == NET_STA ? "STA" : "AP",
                netIP().c_str(), netIP().c_str());
  return true;
}

void webPortalHandle(void) {
  if (s_rebootAt != 0 && millis() > s_rebootAt) {
    ESP.restart();                      // P25-1：保存 Wi-Fi 后延迟重启
  }
  s_server.handleClient();
}
