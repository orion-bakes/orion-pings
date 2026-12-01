/* jellyfish.cpp —— 深海水母实现（P2-10）
 * 伞体 = 两个叠起来的圆（外暗内亮），随正弦呼吸收缩；
 * 5 根触须用直线画，随相位摆动；缓慢上浮，飘出顶部后从底部再来。
 */
#include "jellyfish.h"
#include "config.h"
#include "display.h"
#include "palettes.h"

struct Jelly {
  float x, y, phase;
};

static Jelly s_j[2] = {
  {  60, 180, 0.0f },
  { 170, 220, 2.1f },
};
static bool s_active = false;

void jellyfishInit(void) {}

void jellyfishSetActive(bool on) {
  s_active = on;
}

void jellyfishTick(void) {
  if (!s_active) return;
  uint16_t dim    = palScale(palGlow(), 120);   // 外层暗荧光
  uint16_t bright = palScale(palGlow(), 220);   // 内层亮荧光
  for (auto &jf : s_j) {
    jf.phase += 0.06f;
    float pulse = sinf(jf.phase);
    int16_t r = (int16_t)(9 + pulse * 2);       // 伞体呼吸收缩
    int16_t x = (int16_t)(jf.x + sinf(jf.phase * 0.4f) * 6);
    int16_t y = (int16_t)jf.y;
    canvas.fillCircle(x, y, r, dim);
    canvas.fillCircle(x, y - 1, r - 3, bright);
    for (int8_t t = -2; t <= 2; t++) {          // 5 根触须
      int16_t tx = x + t * 3;
      canvas.drawLine(tx, y + r - 2,
                      tx + (int16_t)(sinf(jf.phase + t) * 2), y + r + 8, dim);
    }
    jf.y -= 0.12f;                              // 缓慢上浮
    if (jf.y < 20) jf.y = CYBER_TFT_HEIGHT + 10;
  }
}
