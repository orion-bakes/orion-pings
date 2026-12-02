/* caustics.cpp —— 焦散光斑实现（P25-2 / F10）
 * 14 个光斑分两层（近大远小），缓慢漂移 + 上下微动；
 * 每个光斑画两个同心圆环，靠颜色缩放营造"透亮"感。
 * 全程不逐像素计算，帧耗可忽略。
 */
#include "caustics.h"
#include "config.h"
#include "display.h"
#include "palettes.h"

struct Spot {
  float x, y, r, vx;
  uint8_t depth;   // 0 近（更亮更大）/ 1 远
};

static Spot s_spots[14];

void causticsInit(void) {
  for (auto &s : s_spots) {
    s.x = random(0, CYBER_TFT_WIDTH);
    s.y = random(20, CYBER_TFT_HEIGHT - 60);
    s.r = 5 + random(0, 12);
    s.vx = 0.05f + random(0, 10) / 100.0f;
    s.depth = (s.r > 11) ? 0 : 1;
  }
}

void causticsTick(void) {
  bool deepSea = (palToneIndex() == CYBER_TONE_DEEPSEA);
  for (auto &s : s_spots) {
    s.x += s.vx;
    s.y += sinf(s.x * 0.05f) * 0.15f;   // 随 x 起伏，像随水流
    if (s.x > CYBER_TFT_WIDTH + 20) s.x = -20;
    uint16_t base = deepSea ? palGlow() : (uint16_t)0xFFFF;
    uint8_t dim = (s.depth == 0) ? 70 : 45;
    if (deepSea) dim += 30;
    canvas.drawCircle((int16_t)s.x, (int16_t)s.y, (int16_t)s.r, palScale(base, dim));
    canvas.drawCircle((int16_t)s.x, (int16_t)s.y, (int16_t)(s.r * 0.6f), palScale(base, dim + 25));
  }
}
