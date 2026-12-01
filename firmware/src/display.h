#pragma once
/* display.h —— 屏幕模块（ST7789 + LovyanGFX）
 * 提供全局屏幕对象 lcd，以及初始化 / 背光 / 测试图案三个函数。
 */
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "config.h"

// 自定义屏幕设备类：把"总线(怎么传数据)"和"面板(什么屏)"告诉图形库
class LGFX_ST7789 : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel;   // 面板驱动：ST7789
  lgfx::Bus_SPI      _bus;     // 总线：SPI
public:
  LGFX_ST7789(void) {
    { // 1) SPI 总线参数
      auto cfg       = _bus.config();
      cfg.spi_host   = SPI2_HOST;            // ESP32-S3 通用 SPI 主机
      cfg.spi_mode   = 0;
      cfg.freq_write = CYBER_TFT_SPI_FREQ;   // 写速度，花屏就调低 config.h 里的值
      cfg.freq_read  = 16000000;
      cfg.pin_sclk   = CYBER_TFT_SCLK;
      cfg.pin_mosi   = CYBER_TFT_MOSI;
      cfg.pin_dc     = CYBER_TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    { // 2) 面板参数
      auto cfg      = _panel.config();
      cfg.pin_cs    = CYBER_TFT_CS;
      cfg.pin_rst   = CYBER_TFT_RST;
      cfg.pin_busy  = -1;
      cfg.panel_width  = CYBER_TFT_WIDTH;
      cfg.panel_height = CYBER_TFT_HEIGHT;
      cfg.invert   = true;                   // IPS ST7789 通常需反色；颜色不对改 false
      cfg.rgb_order = false;                 // 若红蓝颠倒改 true
      _panel.config(cfg);
    }
    setPanel(&_panel);
  }
};

extern LGFX_ST7789 lcd;            // 全局屏幕对象（定义在 display.cpp）

// —— Phase 2 新增（P2-1）：整帧画布，所有场景先画进画布再一口气推屏 ——
extern lgfx::LGFX_Sprite canvas;   // 240×240 RGB565 画布（存 PSRAM）
bool initCanvas(void);             // 创建画布（成功返回 true）
void canvasPush(void);             // 画布推屏（每帧末尾调用一次）
void drawBackground(void);         // 用当前色调画垂直渐变水体背景

bool initDisplay(void);            // 初始化屏幕
void initBacklight(void);          // 背光 PWM 初始化（日间亮度）
void setBacklight(uint8_t duty);   // 设置背光 0~255（深海模式调暗用）
void drawTestPattern(void);        // P1-5 测试图案：色条 + 色块 + 文字
