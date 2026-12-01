#pragma once
/* palettes.h —— 皮肤与水体配色系统（P2-2）
 * 双击切换（P2-6，已确认方案：皮肤/色调交替推进）；所有切换带 ~0.9s 平滑渐变。
 * 深海休眠模式（P2-9/P2-10）通过 palettesSetTone(CYBER_TONE_DEEPSEA) 强制切换。
 */
#include <Arduino.h>

// 当前渐变生效的颜色（每帧 palettesTick 更新）
uint16_t palFishColor(uint8_t slot);  // 鱼身颜色 slot=0/1/2（同皮肤内三色错落）
uint16_t palFishFin(void);            // 鱼鳍/尾巴颜色
uint16_t palBgTop(void);              // 水体渐变顶部
uint16_t palBgBottom(void);           // 水体渐变底部
uint16_t palGlow(void);               // 发光色（气泡/水母/烟花）
uint16_t palScale(uint16_t color, uint8_t num); // 把颜色按亮度 0~255 缩放（调暗用）

void    palettesInit(void);
void    palettesTick(void);           // 每帧调用：驱动渐变
void    palettesAdvanceSkin(void);    // 下一套皮肤（轮换，跳过深海休眠）
void    palettesAdvanceTone(void);    // 下一套水体色调（同上）
void    palettesSetSkin(uint8_t idx); // 指定皮肤（网页 API 用）
void    palettesSetTone(uint8_t idx); // 指定色调（网页 API / 深海模式用）
uint8_t palSkinIndex(void);
uint8_t palToneIndex(void);
uint8_t palSkinCount(void);
uint8_t palToneCount(void);

#define CYBER_TONE_DEEPSEA 4          // 深海休眠色调在色调表中的下标
