#pragma once
/* fish.h —— 赛博鱼群引擎（P2-1 游动 / P2-5 受惊与聚拢） */
#include <Arduino.h>

enum FishMood : uint8_t {
  FISH_CALM = 0,     // 平静巡游
  FISH_SCARED,       // 受惊四散（短按第一阶段）
  FISH_CURIOUS,      // 好奇围拢（短按第二阶段）
};

void fishInit(void);
void fishTick(void);      // 每帧调用：更新所有鱼 + 画进 canvas
void fishStartleAndGather(int16_t sx, int16_t sy, int16_t gx, int16_t gy);
                          // P2-5 短按：从 (sx,sy) 受惊四散，随后围拢到 (gx,gy)
bool fishIsBusy(void);    // 受惊/聚拢特效进行中？
bool fishNear(int16_t x, int16_t y, uint16_t r);  // 有鱼靠近该点？（P25-3 水草互动用）
