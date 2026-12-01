/* palettes.cpp —— 配色数据与渐变实现（P2-2）
 * 颜色内部用 RGB888 便于线性插值，输出时转屏幕的 RGB565。
 */
#include "palettes.h"
#include "config.h"

struct RGB { uint8_t r, g, b; };

// —— 皮肤表：鱼身亮色 / 鱼身暗色 / 鱼鳍（眼睛固定白色，不进表）——
static const RGB SKINS[][3] = {
  { {  0,255,102}, {  0,204, 68}, {255,  0,255} },  // 0 赛博绿紫
  { {255, 68,136}, {204, 34,102}, {  0,255,255} },  // 1 热粉霓虹
  { {255,204,  0}, {255,136,  0}, {255,  0, 68} },  // 2 黑金 cyber
  { { 68,221,255}, { 34,136,204}, {170,  0,255} },  // 3 冰蓝幻彩
};
static const uint8_t SKIN_COUNT = sizeof(SKINS) / sizeof(SKINS[0]);

// —— 水体色调表：背景上 / 背景下 / 发光色（4 号为深海休眠专用，不参与轮换）——
static const RGB TONES[][3] = {
  { { 16, 16, 48}, {  0, 51, 68}, {  0,255,170} },  // 0 霓虹夜
  { { 26,  0, 51}, { 51,  0,102}, {255,102,255} },  // 1 深紫幻境
  { {  0, 32, 48}, {  0, 85,102}, {102,255,255} },  // 2 深渊青
  { { 10, 10, 10}, { 34, 26,  0}, {255,215,  0} },  // 3 黑金午夜
  { {  0,  5, 18}, {  0, 17, 34}, {  0,229,255} },  // 4 深海休眠
};
static const uint8_t TONE_COUNT = sizeof(TONES) / sizeof(TONES[0]);

// —— 当前渐变中的有效颜色 ——
static RGB s_curSkin[3], s_tgtSkin[3];
static RGB s_curTone[3], s_tgtTone[3];
static uint8_t  s_skinIdx = 0, s_toneIdx = 0;
static uint32_t s_fadeStart = 0;
static const uint32_t FADE_MS = CYBER_PALETTE_FADE_MS;

static inline uint8_t lerp8(uint8_t a, uint8_t b, uint32_t t) {  // t: 0~256
  return (uint8_t)((a * (256 - t) + b * t) >> 8);
}
static inline uint16_t rgb565(const RGB &c) {
  return ((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3);
}
static void loadTarget(uint8_t skinIdx, uint8_t toneIdx) {
  for (int i = 0; i < 3; i++) {
    s_tgtSkin[i] = SKINS[skinIdx][i];
    s_tgtTone[i] = TONES[toneIdx][i];
  }
}
static void startFade(void) { s_fadeStart = millis(); }

void palettesInit(void) {
  loadTarget(0, 0);
  for (int i = 0; i < 3; i++) { s_curSkin[i] = s_tgtSkin[i]; s_curTone[i] = s_tgtTone[i]; }
}

void palettesTick(void) {
  uint32_t el = millis() - s_fadeStart;
  uint32_t t = (el >= FADE_MS) ? 256 : (el * 256 / FADE_MS);
  for (int i = 0; i < 3; i++) {
    s_curSkin[i].r = lerp8(s_curSkin[i].r, s_tgtSkin[i].r, t);
    s_curSkin[i].g = lerp8(s_curSkin[i].g, s_tgtSkin[i].g, t);
    s_curSkin[i].b = lerp8(s_curSkin[i].b, s_tgtSkin[i].b, t);
    s_curTone[i].r = lerp8(s_curTone[i].r, s_tgtTone[i].r, t);
    s_curTone[i].g = lerp8(s_curTone[i].g, s_tgtTone[i].g, t);
    s_curTone[i].b = lerp8(s_curTone[i].b, s_tgtTone[i].b, t);
  }
}

void palettesAdvanceSkin(void) { s_skinIdx = (s_skinIdx + 1) % SKIN_COUNT; loadTarget(s_skinIdx, s_toneIdx); startFade(); }
void palettesAdvanceTone(void) { s_toneIdx = (s_toneIdx + 1) % (TONE_COUNT - 1); loadTarget(s_skinIdx, s_toneIdx); startFade(); }
void palettesSetSkin(uint8_t idx) { if (idx < SKIN_COUNT) { s_skinIdx = idx; loadTarget(idx, s_toneIdx); startFade(); } }
void palettesSetTone(uint8_t idx) { if (idx < TONE_COUNT) { s_toneIdx = idx; loadTarget(s_skinIdx, idx); startFade(); } }

uint8_t palSkinIndex(void) { return s_skinIdx; }
uint8_t palToneIndex(void) { return s_toneIdx; }
uint8_t palSkinCount(void) { return SKIN_COUNT; }
uint8_t palToneCount(void) { return TONE_COUNT; }

uint16_t palFishColor(uint8_t slot) {
  if (slot == 0) return rgb565(s_curSkin[0]);
  if (slot == 1) return rgb565(s_curSkin[1]);
  return rgb565(s_curSkin[2]);
}
uint16_t palFishFin(void)   { return rgb565(s_curSkin[2]); }
uint16_t palBgTop(void)     { return rgb565(s_curTone[0]); }
uint16_t palBgBottom(void)  { return rgb565(s_curTone[1]); }
uint16_t palGlow(void)      { return rgb565(s_curTone[2]); }

// 颜色按亮度等比缩放（烟花衰减 / 水母暗光都靠它）
uint16_t palScale(uint16_t color, uint8_t num) {
  uint8_t r = (uint8_t)(((color >> 11) & 0x1F) * num / 255);
  uint8_t g = (uint8_t)(((color >> 5)  & 0x3F) * num / 255);
  uint8_t b = (uint8_t)((color & 0x1F) * num / 255);
  return (uint16_t)((r << 11) | (g << 5) | b);
}
