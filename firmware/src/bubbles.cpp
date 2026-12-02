/* bubbles.cpp —— 水底发光气泡实现（P2-8）
 * 气泡从底部生成，带左右轻微摇摆地上升，到水面（顶部）消失。
 */
#include "bubbles.h"
#include "config.h"
#include "display.h"
#include "palettes.h"

struct Bubble {
  float x, y, r, vy;
  float wob;       // 左右摇摆相位
  bool alive;
};

static Bubble s_b[24];
static uint32_t s_streamUntil = 0;
static uint32_t s_lastSpawnMs = 0;

void bubblesInit(void) {
  for (auto &b : s_b) b.alive = false;
}

static void spawn(float x) {
  for (auto &b : s_b) {
    if (b.alive) continue;
    b.alive = true;
    b.x = x;
    b.y = CYBER_TFT_HEIGHT - 6;
    b.r  = 1.5f + random(0, 30) / 10.0f;      // 1.5~4.4 像素
    b.vy = 0.5f + random(0, 15) / 10.0f;      // 上升速度
    b.wob = random(0, 628) / 100.0f;
    return;
  }
}

void bubblesStartStream(uint16_t durationMs) {
  s_streamUntil = millis() + durationMs;
}

void bubblesAmbientSpawn(void) {
  spawn(random(10, CYBER_TFT_WIDTH - 10));
}

void bubblesSpawnAt(int16_t x) {
  spawn((float)x);
}

void bubblesTick(void) {
  uint32_t now = millis();
  // 彩蛋气泡流：持续期间按节拍生成
  if (now < s_streamUntil && now - s_lastSpawnMs >= CYBER_BUBBLE_SPAWN_MS) {
    s_lastSpawnMs = now;
    spawn(random(30, CYBER_TFT_WIDTH - 30));
  }
  uint16_t ring = palScale(palGlow(), 200);   // 泡壁
  uint16_t dot  = palScale(palGlow(), 255);   // 高光点
  for (auto &b : s_b) {
    if (!b.alive) continue;
    b.y -= b.vy;
    b.wob += 0.25f;
    if (b.y < 30) { b.alive = false; continue; }   // 升到水面就破
    float xx = b.x + sinf(b.wob) * 1.5f;
    canvas.drawCircle((int16_t)xx, (int16_t)b.y, (int16_t)b.r, ring);
    canvas.fillCircle((int16_t)xx, (int16_t)(b.y - b.r / 2), 1, dot);
  }
}
