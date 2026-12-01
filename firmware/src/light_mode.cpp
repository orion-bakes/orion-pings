/* light_mode.cpp —— 光敏迟滞调光实现（P2-9）
 * 采样（500ms 节拍）→ 施密特迟滞判断（800/1300）→ 5 秒延时防抖
 * → 背光 PWM 平滑斜坡（每 50ms 走一小步）→ 切换深海/日间配色与水母。
 */
#include "light_mode.h"
#include "config.h"
#include "display.h"
#include "sensors.h"
#include "palettes.h"
#include "jellyfish.h"

static ReefLightMode s_mode = LIGHT_DAY;
static uint8_t  s_duty = CYBER_BACKLIGHT_DAY;    // 当前背光
static uint8_t  s_target = CYBER_BACKLIGHT_DAY;  // 目标背光（斜坡终点）
static uint32_t s_belowMs = 0, s_aboveMs = 0;    // 连续低于/高于阈值的累计时长
static uint32_t s_lastSampleMs = 0, s_lastStepMs = 0;
static uint8_t  s_savedTone = 0;                 // 入深海前记住白天用的色调
static bool     s_savedToneValid = false;

// 前置声明（函数体在文件后面）
static void enterNight(void);
static void enterDay(void);

void lightModeInit(void) {
  s_duty = CYBER_BACKLIGHT_DAY;
  s_target = s_duty;
  setBacklight(s_duty);
}

static void enterNight(void) {
  s_mode = LIGHT_NIGHT;
  s_belowMs = 0;
  s_target = CYBER_BACKLIGHT_NIGHT;
  s_savedTone = palToneIndex();          // 记住白天的色调，醒来时还原
  s_savedToneValid = true;
  palettesSetTone(CYBER_TONE_DEEPSEA);   // 深海休眠配色（渐变过渡）
  jellyfishSetActive(true);              // 水母出场
  Serial.println("[MODE] -> 深海休眠");
}

static void enterDay(void) {
  s_mode = LIGHT_DAY;
  s_aboveMs = 0;
  s_target = CYBER_BACKLIGHT_DAY;
  palettesSetTone(s_savedToneValid ? s_savedTone : 0);
  jellyfishSetActive(false);
  Serial.println("[MODE] -> 日间高亮");
}

void lightModeTick(void) {
  uint32_t now = millis();
  // 1) 按节拍采样 + 施密特迟滞判断 + 5 秒防抖
  if (now - s_lastSampleMs >= CYBER_LIGHT_SAMPLE_MS) {
    s_lastSampleMs = now;
    uint16_t lux = readLightRaw();
    if (lux < CYBER_LIGHT_DIM_THRESH) {
      s_belowMs += CYBER_LIGHT_SAMPLE_MS;
      s_aboveMs = 0;
    } else if (lux > CYBER_LIGHT_BRIGHT_THRESH) {
      s_aboveMs += CYBER_LIGHT_SAMPLE_MS;
      s_belowMs = 0;
    } else {
      s_belowMs = 0;                     // 迟滞区间：什么都不做
      s_aboveMs = 0;
    }
    if (s_mode == LIGHT_DAY && s_belowMs >= CYBER_LIGHT_DEBOUNCE_MS) {
      enterNight();
    } else if (s_mode == LIGHT_NIGHT && s_aboveMs >= CYBER_LIGHT_DEBOUNCE_MS) {
      enterDay();
    }
  }
  // 2) 背光平滑斜坡：每 50ms 走一小步，绝不跳变
  if (s_duty != s_target && now - s_lastStepMs >= CYBER_DIM_STEP_MS) {
    s_lastStepMs = now;
    if (s_duty < s_target) {
      s_duty += CYBER_DIM_STEP_SIZE;
      if (s_duty > s_target) s_duty = s_target;
    } else {
      s_duty -= CYBER_DIM_STEP_SIZE;
      if (s_duty < s_target) s_duty = s_target;
    }
    setBacklight(s_duty);
  }
}

ReefLightMode lightModeCurrent(void) { return s_mode; }
uint8_t lightModeDuty(void) { return s_duty; }

void lightModeSetBrightness(uint8_t duty) {
  s_target = duty;    // 手动设定目标（下次模式切换时会被模式值接管）
}
