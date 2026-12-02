/* morse.cpp —— 摩斯心跳背光实现（P25-5 / F13）
 * 把情话展开成"亮/暗"段时间轴（亮 = 点 200ms / 划 600ms），
 * 主循环每帧查表取当前段，输出 ±14 的背光微调量。
 * 背光低于阈值时自动休眠（黑暗里看不见，别折腾 LCD 寿命）。
 */
#include "morse.h"
#include <string.h>
#include "config.h"
#include "light_mode.h"

// 摩斯电码标准表（国际通用，不是可调参数）
static const char* MORSE_AZ[26] = {
  ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..",
  ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.",
  "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.."
};

#define MAX_SEG 96
static uint8_t  s_segOn[MAX_SEG];      // 1=亮 0=暗
static uint16_t s_segDur[MAX_SEG];     // 持续 ms
static uint8_t  s_segCount = 0;
static uint32_t s_totalMs = 0;
static bool     s_active = false;

static void pushSeg(uint8_t on, uint16_t dur) {
  if (s_segCount >= MAX_SEG) return;
  s_segOn[s_segCount] = on;
  s_segDur[s_segCount] = dur;
  s_segCount++;
  s_totalMs += dur;
}

void morseConfigure(const char* msg) {
  s_segCount = 0;
  s_totalMs = 0;
  if (msg == nullptr) msg = "";
  for (const char* p = msg; *p && s_segCount < MAX_SEG - 4; p++) {
    char c = *p;
    if (c == ' ') {
      pushSeg(0, 1400);               // 词间空隙
      continue;
    }
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    if (c >= 'A' && c <= 'Z') {
      for (const char* q = MORSE_AZ[c - 'A']; *q; q++) {
        pushSeg(1, (*q == '-') ? 600 : 200);
        pushSeg(0, 200);              // 符号内间隔
      }
      pushSeg(0, 400);                // 字母间空隙
    }
    // 数字/标点暂不支持，静默跳过
  }
  if (s_segCount == 0) pushSeg(0, 1000);   // 空情话兜底
  pushSeg(0, 2000);                        // 整句结束后停顿再循环
}

void morseTick(bool idle) {
  s_active = idle;
}

int8_t morseOffset(void) {
  if (!s_active) return 0;
  if (lightModeDuty() < CYBER_MORSE_MIN_DUTY) return 0;   // 太暗看不见，不折腾
  uint32_t pos = millis() % s_totalMs;
  for (uint8_t i = 0; i < s_segCount; i++) {
    if (pos < s_segDur[i]) {
      return s_segOn[i] ? (int8_t)CYBER_MORSE_ON_OFFSET : (int8_t)-CYBER_MORSE_OFF_OFFSET;
    }
    pos -= s_segDur[i];
  }
  return 0;
}
