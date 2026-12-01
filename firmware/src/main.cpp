/* main.cpp —— CyberReef 主程序（Phase 2 集成版）
 * 固定节拍主循环驱动所有模块：配色渐变 → 光敏调光 → 手势 → 场景绘制 → 推屏。
 * 手势交互（P2-5/6/8）与深海模式（P2-9/10）在此接线。
 */
#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "palettes.h"
#include "fish.h"
#include "fireworks.h"
#include "bubbles.h"
#include "jellyfish.h"
#include "touch_gestures.h"
#include "light_mode.h"
#include "web_portal.h"

// —— 主循环节拍 ——
static uint32_t s_lastFrameMs = 0, s_lastFpsMs = 0, s_lastAmbientMs = 0;
static uint32_t s_frameCount = 0, s_fps = 0;
static bool s_nextIsSkin = true;   // P2-6 双击交替开关：true → 下次换皮肤

// 手势事件 → 各模块行为（P2-5 / P2-6 / P2-8）
static void onGesture(GestureEvent ev) {
  switch (ev) {
    case GESTURE_SHORT:
      // P2-5：从屏幕中心受惊四散 → 围拢到右下角（心形焊盘方位 = "指尖"）
      fishStartleAndGather(CYBER_TFT_WIDTH / 2, CYBER_TFT_HEIGHT / 2,
                           CYBER_TFT_WIDTH - 45, CYBER_TFT_HEIGHT - 45);
      Serial.println("[GEST] short -> 四散+围拢");
      break;
    case GESTURE_DOUBLE:
      // P2-6（已确认方案）：交替切换皮肤 / 水体色调
      if (s_nextIsSkin) {
        palettesAdvanceSkin();
        Serial.println("[GEST] double -> 皮肤");
      } else {
        palettesAdvanceTone();
        Serial.println("[GEST] double -> 色调");
      }
      s_nextIsSkin = !s_nextIsSkin;
      break;
    case GESTURE_LONG:
      // P2-8：背景放一朵烟花 + 水底升起气泡流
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
  Serial.println("\n[CyberReef] booting... Phase-2 core");

  initBacklight();            // 背光先亮起（日间亮度）
  initDisplay();              // 屏幕初始化
  drawTestPattern();          // 开机自检图案，停留 1.5 秒
  delay(1500);

  initCanvas();               // P2-1 整帧画布（PSRAM）
  palettesInit();             // P2-2 配色系统
  fishInit();                 // P2-1 鱼群
  fireworksInit();            // P2-7 烟花
  bubblesInit();              // P2-8 气泡
  jellyfishInit();            // P2-10 水母（默认隐藏）
  gesturesInit();             // P2-3/P2-4 触摸基线 + 手势状态机
  lightModeInit();            // P2-9 光敏迟滞调光

  if (webPortalBegin()) {     // P2-11 网页控制端
    Serial.println("[WEB ] portal started");
  } else {
    Serial.println("[WEB ] AP start FAILED (continue offline)");
  }
  Serial.println("[CyberReef] setup done, enter loop");
}

void loop(void) {
  uint32_t now = millis();
  if (now - s_lastFrameMs >= CYBER_FRAME_INTERVAL_MS) {   // 固定节拍 ~30fps
    s_lastFrameMs = now;
    s_frameCount++;

    palettesTick();     // 配色渐变推进
    lightModeTick();    // 光敏调光与深海模式判定
    gesturesTick();     // 触摸基线与手势识别
    onGesture(gesturesPoll());

    drawBackground();   // 水体渐变背景
    bubblesTick();      // 特效层：气泡
    fireworksTick();    // 特效层：烟花
    jellyfishTick();    // 特效层：深海模式水母
    fishTick();         // 鱼群（最上层）
    canvasPush();       // 整帧推屏
  }
  if (now - s_lastAmbientMs >= 800) {   // 氛围气泡（低频，保持画面有生命感）
    s_lastAmbientMs = now;
    bubblesAmbientSpawn();
  }
  if (now - s_lastFpsMs >= 1000) {      // 每秒报一次帧率
    s_lastFpsMs = now;
    s_fps = s_frameCount;
    s_frameCount = 0;
    Serial.printf("[FPS ] %u\n", (unsigned)s_fps);
  }
  webPortalHandle();                    // 响应浏览器请求
}
