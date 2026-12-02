/* fish.cpp —— 赛博鱼群引擎实现
 * 游动 = 直线前进 + 正弦上下摆 + 偶尔随机变速；到边界掉头并左右翻面。
 * 鱼的图形用椭圆身体 + 三角尾巴程序化画出（不用图片数组，省内存）。
 */
#include "fish.h"
#include "config.h"
#include "display.h"
#include "palettes.h"

struct CyberFish {
  float x, y;          // 位置
  float vx, vy;        // 速度
  bool  facingRight;   // 朝向（影响画法翻面）
  uint8_t slot;        // 颜色槽 0/1/2（同一皮肤内三色错落）
  uint8_t size;        // 体型档 0小 / 1中 / 2大
  float phase;         // 摆尾与游动相位
};

static CyberFish s_fish[CYBER_FISH_COUNT];
static FishMood  s_mood = FISH_CALM;
static uint32_t  s_moodUntil = 0;       // 当前情绪的截止时刻
static float     s_targetX = 0, s_targetY = 0;
static const uint8_t FISH_W[3] = {14, 18, 22};   // 体长（像素）
static const uint8_t FISH_H[3] = { 8, 10, 12};   // 体高

void fishInit(void) {
  for (uint8_t i = 0; i < CYBER_FISH_COUNT; i++) {
    CyberFish &f = s_fish[i];
    f.x = random(20, CYBER_TFT_WIDTH - 40);
    f.y = random(40, CYBER_TFT_HEIGHT - 60);
    f.vx = (i % 2 == 0 ? 1.0f : -1.0f) * (0.5f + (i % 3) * 0.25f); // 速度、方向各有差异
    f.vy = (random(0, 3) - 1) * 0.05f;
    f.facingRight = f.vx > 0;
    f.slot = i % 3;
    f.size = i % 3;
    f.phase = i * 1.3f;
  }
}

void fishStartleAndGather(int16_t sx, int16_t sy, int16_t gx, int16_t gy) {
  if (s_mood != FISH_CALM) return;      // 特效进行中不重复触发（防连按刷屏）
  s_mood = FISH_SCARED;
  s_moodUntil = millis() + CYBER_FISH_SCARE_MS;
  s_targetX = gx;
  s_targetY = gy;
  for (auto &f : s_fish) {              // 从惊吓点向四周逃散
    float dx = f.x - sx, dy = f.y - sy;
    float d = sqrtf(dx * dx + dy * dy) + 0.1f;   // +0.1 防除零
    f.vx = dx / d * 3.2f;
    f.vy = dy / d * 2.4f;
    f.facingRight = f.vx > 0;
  }
}

// 单条鱼的运动（按当前情绪）
static void swim(CyberFish &f) {
  if (s_mood == FISH_CALM) {
    if (random(0, 400) == 0) f.vx += (random(0, 7) - 3) * 0.1f;  // 偶尔随机变速
    if (f.vx >  1.2f) f.vx =  1.2f;
    if (f.vx < -1.2f) f.vx = -1.2f;
    f.x += f.vx;
    f.y += f.vy + sinf(f.phase) * 0.35f;                          // 波浪式游动
  } else if (s_mood == FISH_SCARED) {
    f.x += f.vx;
    f.y += f.vy;
    f.vx *= 0.96f;                                                // 惊慌逐渐平息
    f.vy *= 0.96f;
  } else {                                                        // FISH_CURIOUS：好奇围向指尖
    f.vx += (s_targetX - f.x) * 0.0016f;
    f.vy += (s_targetY - f.y) * 0.0016f;
    if (f.vx >  1.6f) f.vx =  1.6f;
    if (f.vx < -1.6f) f.vx = -1.6f;
    if (f.vy >  1.2f) f.vy =  1.2f;
    if (f.vy < -1.2f) f.vy = -1.2f;
    f.x += f.vx;
    f.y += f.vy;
  }
  f.phase += 0.22f;
  // 屏幕边界：掉头 + 翻面
  uint8_t w = FISH_W[f.size];
  if (f.x < 4)                        { f.x = 4;                         f.vx =  fabsf(f.vx); f.facingRight = true;  }
  if (f.x > CYBER_TFT_WIDTH - w - 4)  { f.x = CYBER_TFT_WIDTH - w - 4;   f.vx = -fabsf(f.vx); f.facingRight = false; }
  if (f.y < 30)                       { f.y = 30;                        f.vy =  fabsf(f.vy); }
  if (f.y > CYBER_TFT_HEIGHT - 40)    { f.y = CYBER_TFT_HEIGHT - 40;     f.vy = -fabsf(f.vy); }
}

// 画一条鱼：椭圆身体 + 三角尾（左右翻面 + 摆尾）+ 白色眼睛
static void drawFish(const CyberFish &f) {
  uint8_t w = FISH_W[f.size], h = FISH_H[f.size];
  int16_t x = (int16_t)f.x, y = (int16_t)f.y;
  uint16_t body = palFishColor(f.slot);
  uint16_t fin  = palFishFin();
  int16_t wag = (int16_t)(sinf(f.phase * 2.0f) * 2);   // 尾巴左右摆
  if (f.facingRight) {
    canvas.fillEllipse(x + w / 2, y, w / 2, h / 2, body);
    canvas.fillTriangle(x, y, x - w / 3, y - h / 3 + wag, x - w / 3, y + h / 3 + wag, fin);
    canvas.fillRect(x + w / 2 + 2, y - 2, 2, 2, 0xFFFF);          // 眼睛
  } else {
    canvas.fillEllipse(x + w / 2, y, w / 2, h / 2, body);
    canvas.fillTriangle(x + w, y, x + w + w / 3, y - h / 3 + wag, x + w + w / 3, y + h / 3 + wag, fin);
    canvas.fillRect(x + w / 2 - 4, y - 2, 2, 2, 0xFFFF);
  }
}

void fishTick(void) {
  uint32_t now = millis();
  if (s_mood == FISH_SCARED && now >= s_moodUntil) {
    s_mood = FISH_CURIOUS;                        // 四散结束 → 转入好奇围拢
    s_moodUntil = now + CYBER_FISH_GATHER_MS;
  } else if (s_mood == FISH_CURIOUS && now >= s_moodUntil) {
    s_mood = FISH_CALM;                           // 围拢结束 → 回归平静
  }
  for (uint8_t i = 0; i < CYBER_FISH_COUNT; i++) {
    swim(s_fish[i]);
    drawFish(s_fish[i]);
  }
}

bool fishIsBusy(void) { return s_mood != FISH_CALM; }

bool fishNear(int16_t x, int16_t y, uint16_t r) {
  for (auto &f : s_fish) {
    float dx = f.x - x, dy = f.y - y;
    if (dx * dx + dy * dy < (float)r * r) return true;
  }
  return false;
}
