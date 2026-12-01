/* sensors.cpp —— 传感器模块实现 */
#include "sensors.h"
#include "config.h"

bool initSensors(void) {
  analogReadResolution(12);   // 12 位 ADC：0~4095，与 SPEC 的 800/1300 阈值口径一致
  return true;
}

uint16_t readTouchRaw(void) {
  return (uint16_t)touchRead(CYBER_TOUCH_PAD);
}

uint16_t readLightRaw(void) {
  return (uint16_t)analogRead(CYBER_LIGHT_ADC);
}
