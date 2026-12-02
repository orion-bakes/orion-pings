/* main.cpp —— CyberReef 主程序（Phase 2.5 集成版）
 * 启动顺序：健康黑匣子 → 配置加载 → 显示/画布 → 场景模块 →
 * 触摸/调光/摩斯 → 网络(双模式) → NTP → 天气 → 看门狗 → 网页。
 * 主循环：固定节拍渲染 + 各模块 tick + 整帧推屏 + 喂狗。
 */
#include <Arduino.h>
#include "config.h"
#include "settings.h"
#include "display.h"
#include "palettes.h"
#include "fish.h"
#include "fireworks.h"
#include "bubbles.h"
#include "jellyfish.h"
#include "caustics.h"
#include "decor.h"
#include "patrol.h"
#include "touch_gestures.h"
#include "light_mode.h"
#include "morse.h"
#include "net_manager.h"
#include "clock_sync.h"
#include "weather.h"
#include "health.h"
#include "web_portal.h"

// —— 主循环节拍 ——
static uint32_t s_lastFrameMs = 0, s_lastFpsMs = 0, s_lastAmbientMs = 0;
static uint32_t s_frameCount = 0, s_fps = 0;
static bool s_nextIsSkin = true;          // P2-6 双击交替开关
static uint32_t s_lastGestureMs = 0;      // 摩斯心跳的"空闲"判定用

// 手势事件 → 各模块行为（P2-5 / P2-6 / P2-8）
static void onGesture(GestureEvent ev) {
  s_lastGestureMs = millis();
  switch (ev) {
    case GESTURE_SHORT:   // P2-5：四散 → 围拢到右下角（心形焊盘方位）
      fishStartleAndGather(CYBER_TFT_WIDTH / 2, CYBER_TFT_HEIGHT / 2,
                           CYBER_TFT_WIDTH - 45, CYBER_TFT_HEIGHT - 45);
      Serial.println("[GEST] short -> 四散+围拢");
      break;
    case GESTURE_DOUBLE:  // P2-6：交替切换皮肤 / 色调
      if (s_nextIsSkin) {
        palettesAdvanceSkin();
        g_cfg.skin = palSkinIndex();          // P25-7 改即存
        Serial.println("[GEST] double -> 皮肤");
      } else {
        palettesAdvanceTone();
        g_cfg.tone = palToneIndex();
        Serial.println("[GEST] double -> 色调");
      }
      settingsSave();
      s_nextIsSkin = !s_nextIsSkin;
      break;
    case GESTURE_LONG:    // P2-8：烟花 + 气泡流
      fireworksBurstRandom();
      bubblesStartStream(CYBER_BUBBLE_STREAM_MS);
      Serial.println("[GEST] long -> 烟花+气泡");
      break;
    default:
      break;
  }
}

void setup(void) {
  Serial.begin(CYBER_SERIAL_BAUD);
  delay(300);
  Serial.println("\n[CyberReef] booting... Phase-2.5");

  healthBoot();               // P25-10：记录本次重启原因与次数
  Serial.printf("[HEAL ] reboot #%u  reason=%s\n",
                healthReboots(), healthResetReason());
  settingsBegin();            // P25-7：加载断电记忆

  initBacklight();
  initDisplay();
  drawTestPattern();          // 开机自检图案
  delay(1500);

  initCanvas();               // P2-1 整帧画布（PSRAM）
  palettesInit();
  palettesSetSkin(g_cfg.skin);   // P25-7 恢复记忆中的皮肤/色调
  palettesSetTone(g_cfg.tone);
  fishInit();
  fireworksInit();
  bubblesInit();
  jellyfishInit();
  causticsInit();             // P25-2 焦散光斑
  decorInit();                // P25-3 视差景观
  gesturesInit();
  touchSetDelta(g_cfg.touchDelta);   // P25-6 恢复校准阈值
  lightModeInit();
  lightModeConfigureSleep(g_cfg.sleepEn, g_cfg.sleepStartMin, g_cfg.sleepEndMin);
  lightModeSetBrightness(g_cfg.brightness);
  morseConfigure(g_cfg.morseMsg);    // P25-5 摩斯情话

  Serial.println("[NET ] connecting (STA 15s timeout if configured)...");
  netBegin();                 // P25-1 AP+STA 双模式
  clockSyncBegin();           // P25-8 NTP（仅 STA 生效）
  weatherBegin();             // P25-4 天气
  healthEnableWDT();          // P25-10 看门狗

  if (webPortalBegin()) {
    Serial.println("[WEB ] portal started");
  } else {
    Serial.println("[WEB ] server start FAILED");
  }
  Serial.println("[CyberReef] setup done, enter loop");
}

void loop(void) {
  healthFeed();               // P25-10 喂狗（卡死 10 秒自动重启自愈）

  uint32_t now = millis();
  if (now - s_lastFrameMs >= CYBER_FRAME_INTERVAL_MS) {   // 固定节拍 ~30fps
    s_lastFrameMs = now;
    s_frameCount++;

    palettesTick();     // 配色渐变
    lightModeTick();    // 调光 / 深海模式 / 就寝熄屏
    gesturesTick();     // 触摸基线 / 手势 / 校准
    onGesture(gesturesPoll());
    weatherTick();      // P25-4 定时拉天气
    morseTick((now - s_lastGestureMs > 10000) && !lightModeSleeping());  // P25-5

    drawBackground();   // 水体渐变（含当前色调）
    causticsTick();     // P25-2 焦散光斑
    patrolTick();       // P25-9 漂移量
    decorTick();        // P25-3 视差景观（含防残影漂移）
    bubblesTick();
    fireworksTick();
    jellyfishTick();
    fishTick();
    weatherTickDraw();  // P25-4 天气视觉层（雨/光柱/灰霾）
    canvasPush();       // 整帧推屏

    // P25-5 摩斯心跳：把微调量叠到当前背光上
    int duty = lightModeDuty() + morseOffset();
    setBacklight((uint8_t)constrain(duty, 0, 255));
  }
  if (now - s_lastAmbientMs >= 800) {   // 氛围气泡
    s_lastAmbientMs = now;
    bubblesAmbientSpawn();
  }
  if (now - s_lastFpsMs >= 1000) {
    s_lastFpsMs = now;
    s_fps = s_frameCount;
    s_frameCount = 0;
    Serial.printf("[FPS ] %u\n", (unsigned)s_fps);
  }
  clockTick();                // P25-8 刷新 NTP 有效性
  webPortalHandle();          // 响应浏览器
}
