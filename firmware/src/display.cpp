/* display.cpp —— 屏幕模块实现（P1-5） */
#include "display.h"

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
