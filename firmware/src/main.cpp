/* main.cpp —— CyberReef 主程序
 * Phase 1 骨架：固定节拍的动画主循环 + 传感器串口打印 + 网页状态服务。
 * 鱼群 / 烟花 / 手势 / 调光等业务在 Phase 2 按模块逐步加入。
 */
#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "sensors.h"
#include "web_portal.h"

// —— 弹跳色块（P1-6 动画发动机的"试验台"）——
static const int16_t BLOCK_SIZE = 24;
static int16_t  s_x = 8,  s_y = 108;        // 色块当前位置
static int16_t  s_dx = 3, s_dy = 2;         // 每帧位移（速度）
static int16_t  s_prevX = -1, s_prevY = -1; // 上一帧位置（用于局部擦除）
static uint32_t s_lastFrameMs = 0, s_lastSampleMs = 0, s_lastFpsMs = 0;
static uint32_t s_frameCount = 0, s_fps = 0;

static void animationStep(void) {
  s_frameCount++;
  // 局部重绘：只擦旧位置、画新位置，不整屏清屏（省 SPI 带宽，帧率稳）
  if (s_prevX >= 0) {
    lcd.fillRect(s_prevX, s_prevY, BLOCK_SIZE, BLOCK_SIZE, 0x0000);
  }
  lcd.fillRect(s_x, s_y, BLOCK_SIZE, BLOCK_SIZE, 0x07E0);  // 赛博绿
  lcd.fillRect(s_x + 8, s_y + 8, 8, 8, 0xF81F);            // 中心霓虹紫点
  s_prevX = s_x;
  s_prevY = s_y;
  // 更新位置并在边界反弹
  s_x += s_dx;
  s_y += s_dy;
  if (s_x <= 0 || s_x + BLOCK_SIZE >= CYBER_TFT_WIDTH)  s_dx = -s_dx;
  if (s_y <= 0 || s_y + BLOCK_SIZE >= CYBER_TFT_HEIGHT) s_dy = -s_dy;
}

void setup(void) {
  Serial.begin(CYBER_SERIAL_BAUD);
  delay(300);
  Serial.println("\n[CyberReef] booting... Phase-1 skeleton");

  initBacklight();          // 背光先亮起
  initDisplay();            // 屏幕初始化
  drawTestPattern();        // P1-5 测试图案，停留 2 秒供检查
  delay(2000);

  initSensors();            // P1-7 / P1-8 传感器初始化

  if (webPortalBegin()) {   // P1-9 网页状态服务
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
    animationStep();
  }
  if (now - s_lastSampleMs >= CYBER_SENSOR_PRINT_MS) {    // 传感器数值打印
    s_lastSampleMs = now;
    Serial.printf("[SENS] touch=%u  light=%u\n",
                  (unsigned)readTouchRaw(), (unsigned)readLightRaw());
  }
  if (now - s_lastFpsMs >= 1000) {                        // 每秒报一次帧率
    s_lastFpsMs = now;
    s_fps = s_frameCount;
    s_frameCount = 0;
    Serial.printf("[FPS ] %u\n", (unsigned)s_fps);
  }
  webPortalHandle();                                      // 处理浏览器请求
}
