/* decor.cpp —— 视差海底景观实现（P25-3 / F11）
 * 三层都用"背景色调的变暗版本"上色，保证与任何配色协调；
 * 水草 = 分段竖线链，正弦摆动 + 鱼靠近时注入"能量"加大摆幅。
 */
#include "decor.h"
#include "config.h"
#include "display.h"
#include "palettes.h"
#include "patrol.h"
#include "fish.h"
#include "bubbles.h"

struct Weed {
  int16_t baseX;
  uint8_t h;       // 高度（像素）
  float phase;
  float energy;    // 被鱼搅动后的额外摆幅能量（0~1，自动衰减）
};

static Weed s_weeds[4];
static int16_t s_stoneX;
static uint32_t s_stoneMs = 0;

void decorInit(void) {
  uint16_t w = CYBER_TFT_WIDTH;
  s_weeds[0] = { (int16_t)(w * 0.10f), 46, 0.0f, 0.0f };
  s_weeds[1] = { (int16_t)(w * 0.22f), 34, 1.7f, 0.0f };
  s_weeds[2] = { (int16_t)(w * 0.78f), 40, 3.1f, 0.0f };
  s_weeds[3] = { (int16_t)(w * 0.90f), 30, 4.4f, 0.0f };
  s_stoneX = (int16_t)(w * 0.50f);
}

void decorTick(void) {
  int16_t ox = (int16_t)patrolOffsetX();
  uint16_t farC  = palScale(palBgBottom(), 70);    // 远景剪影：最暗
  uint16_t midC  = palScale(palBgBottom(), 150);   // 水草
  uint16_t nearC = palScale(palBgBottom(), 190);   // 近景石头

  // —— 远景：沉船剪影（右侧，两层视差里"最慢"的一层）——
  int16_t wx = CYBER_TFT_WIDTH - 66 + ox;
  canvas.fillTriangle(wx, CYBER_TFT_HEIGHT - 8,
                      wx + 52, CYBER_TFT_HEIGHT - 8,
                      wx + 30, CYBER_TFT_HEIGHT - 52, farC);
  canvas.fillRect(wx + 22, CYBER_TFT_HEIGHT - 40, 8, 14, farC);   // 断桅
  canvas.fillCircle(wx + 18, CYBER_TFT_HEIGHT - 26, 2, palScale(palGlow(), 90));  // 舷窗微光
  canvas.fillCircle(wx + 40, CYBER_TFT_HEIGHT - 30, 2, palScale(palGlow(), 70));

  // —— 中景：水草（鱼靠近 → 摆幅瞬间变大，缓慢平息）——
  for (auto &wd : s_weeds) {
    if (fishNear(wd.baseX + ox, CYBER_TFT_HEIGHT - 8, 26)) {
      wd.energy = 1.0f;
    }
    wd.energy *= 0.985f;
    wd.phase += 0.02f + wd.energy * 0.09f;
    for (uint8_t seg = 0; seg < wd.h; seg += 3) {
      float sway = sinf(wd.phase + seg * 0.09f) *
                   (0.35f + seg * 0.045f + wd.energy * seg * 0.30f);
      int16_t sx = wd.baseX + ox + (int16_t)sway;
      canvas.fillRect(sx, CYBER_TFT_HEIGHT - 8 - seg, 2, 3, midC);
    }
  }

  // —— 近景：气泡石 + 石头（石头偶尔吐泡）——
  int16_t bx = s_stoneX + ox;
  canvas.fillCircle(bx, CYBER_TFT_HEIGHT - 6, 6, nearC);
  canvas.fillCircle(bx - 16, CYBER_TFT_HEIGHT - 4, 4, nearC);
  if (millis() - s_stoneMs > 1400) {
    s_stoneMs = millis();
    bubblesSpawnAt(bx);
  }
}
