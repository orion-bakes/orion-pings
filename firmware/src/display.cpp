/* display.cpp —— 屏幕模块实现（P1-5 点屏 / P2-1 整帧画布） */
#include "display.h"
#include "palettes.h"

LGFX_ST7789 lcd;   // 全局屏幕对象

bool initDisplay(void) {
  lcd.init();
  lcd.setRotation(0);        // 旋转方向待实物确认（0/1/2/3）
  lcd.fillScreen(0x0000);    // 黑屏
  return true;
}

void initBacklight(void) {
  // analogWrite 在 arduino-esp32 2.x / 3.x 都可用（约 1kHz PWM），
  // Phase 2 的深海平滑调光继续用它。
  analogWrite(CYBER_TFT_BLK, CYBER_BACKLIGHT_DAY);
}

void setBacklight(uint8_t duty) {
  analogWrite(CYBER_TFT_BLK, duty);
}

void drawTestPattern(void) {
  // 六条竖向色条：证明 RGB 顺序和反色设置正确
  static const uint16_t bars[6] = {
    0xF800,  // 红
    0x07E0,  // 绿
    0x001F,  // 蓝
    0xFFE0,  // 黄
    0x07FF,  // 青
    0xF81F   // 紫
  };
  for (int i = 0; i < 6; i++) {
    lcd.fillRect(i * 40, 0, 40, 170, bars[i]);
  }
  // 中央白色方块：证明坐标定位正确
  lcd.fillRect(100, 100, 40, 40, 0xFFFF);
  // 底部文字：证明文字渲染正常
  lcd.fillRect(0, 170, CYBER_TFT_WIDTH, CYBER_TFT_HEIGHT - 170, 0x0000);
  lcd.setTextColor(0xFFFF, 0x0000);
  lcd.setTextSize(2);
  lcd.setCursor(24, 196);
  lcd.print("CyberReef P1 OK");
  lcd.setTextSize(1);
  lcd.setCursor(24, 222);
  lcd.print("ST7789 240x240 + LovyanGFX");
}

// ==================== Phase 2：整帧画布（P2-1）====================

lgfx::LGFX_Sprite canvas(&lcd);   // 画布挂在屏幕设备上

bool initCanvas(void) {
  canvas.setPsram(true);          // 画布放进 PSRAM（N16R8 有 8MB，随便用）
  canvas.setColorDepth(16);       // RGB565，和屏幕一致
  return canvas.createSprite(CYBER_TFT_WIDTH, CYBER_TFT_HEIGHT) != nullptr;
}

void canvasPush(void) {
  canvas.pushSprite(0, 0);        // 整帧一次性推屏，避免撕裂
}

// RGB565 两色按比例插值（t: 0~255）
static uint16_t lerp565(uint16_t a, uint16_t b, uint8_t t) {
  uint8_t ar = (a >> 11) & 0x1F, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  uint8_t br = (b >> 11) & 0x1F, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  uint8_t r  = (ar * (255 - t) + br * t) / 255;
  uint8_t g  = (ag * (255 - t) + bg * t) / 255;
  uint8_t bl = (ab * (255 - t) + bb * t) / 255;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

void drawBackground(void) {
  uint16_t top = palBgTop(), bottom = palBgBottom();
  for (int y = 0; y < CYBER_TFT_HEIGHT; y++) {
    uint8_t t = (uint8_t)((int32_t)y * 255 / (CYBER_TFT_HEIGHT - 1));
    canvas.drawFastHLine(0, y, CYBER_TFT_WIDTH, lerp565(top, bottom, t));
  }
}
