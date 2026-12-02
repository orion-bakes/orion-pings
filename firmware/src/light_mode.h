#pragma once
/* light_mode.h —— 环境光自适应"深海休眠模式"（P2-9，联动 P2-10）
 * SPEC F3：低于 800 持续 5 秒 → 入深海；高于 1300 持续 5 秒 → 回日间。
 * 800~1300 是迟滞区间，什么都不做（傍晚临界不闪烁的解药）。
 */
#include <Arduino.h>

enum ReefLightMode : uint8_t {
  LIGHT_DAY = 0,     // 日间高亮
  LIGHT_NIGHT,       // 深海休眠（暗光 + 荧光配色 + 水母）
};

void lightModeInit(void);
void lightModeTick(void);              // 主循环调用：采样/迟滞/防抖/平滑调光/切配色
ReefLightMode lightModeCurrent(void);
uint8_t lightModeDuty(void);           // 当前背光值（网页状态用）
void lightModeSetBrightness(uint8_t duty);  // 网页手动调亮度（模式切换前有效）
void lightModeConfigureSleep(bool en, uint16_t startMin, uint16_t endMin); // P25-11 就寝熄屏
bool lightModeSleeping(void);          // 熄屏中？（网页状态/其他模块避让用）
