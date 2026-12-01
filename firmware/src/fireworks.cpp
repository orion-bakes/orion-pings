/* fireworks.cpp —— 像素烟花粒子引擎实现（P2-7）
 * 每个粒子：位置 / 速度 / 颜色 / 寿命。炸开时向四周随机喷出，
 * 受重力下坠，逐帧变暗（palScale 按寿命缩色），熄灭即回收。
 */
#include "fireworks.h"
#include "config.h"
#include "display.h"
#include "palettes.h"

struct Particle {
  float x, y, vx, vy;
  uint16_t color;
  uint8_t life;      // 255 → 0，衰减到 0 熄灭
  bool alive;
};

static Particle s_p[CYBER_FIREWORK_PARTICLES];
static bool s_hasActive = false;

void fireworksInit(void) {
  for (auto &p : s_p) p.alive = false;
}

void fireworksBurstAt(int16_t cx, int16_t cy) {
  float baseAng = random(0, 628) / 100.0f;   // 整朵烟花随机转个角度
  uint16_t cGlow = palGlow();
  uint16_t cFin  = palFishFin();
  for (uint8_t i = 0; i < CYBER_FIREWORK_PARTICLES; i++) {
    Particle &p = s_p[i];
    p.alive = true;
    p.x = cx;
    p.y = cy;
    float ang = baseAng + (6.283f * i) / CYBER_FIREWORK_PARTICLES;  // 均匀一圈
    float sp  = 1.2f + (random(0, 12) / 10.0f);                     // 速度随机
    p.vx = cosf(ang) * sp;
    p.vy = sinf(ang) * sp;
    p.color = (i % 3 == 0) ? (uint16_t)0xFFFF : (i % 3 == 1 ? cGlow : cFin);
    p.life = 255;
  }
  s_hasActive = true;
}

void fireworksBurstRandom(void) {
  fireworksBurstAt(random(60, CYBER_TFT_WIDTH - 60), random(50, CYBER_TFT_HEIGHT / 2));
}

void fireworksTick(void) {
  if (!s_hasActive) return;
  s_hasActive = false;
  for (auto &p : s_p) {
    if (!p.alive) continue;
    p.x += p.vx;
    p.y += p.vy;
    p.vy += 0.055f;        // 重力
    p.life -= 5;           // 每帧衰减（约 1 秒生命）
    if (p.life <= 8 || p.x < 0 || p.x >= CYBER_TFT_WIDTH || p.y >= CYBER_TFT_HEIGHT) {
      p.alive = false;
      continue;
    }
    s_hasActive = true;
    canvas.fillRect((int16_t)p.x, (int16_t)p.y, 2, 2, palScale(p.color, p.life));
  }
}

bool fireworksBusy(void) { return s_hasActive; }
