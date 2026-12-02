#pragma once
/* decor.h —— 视差海底景观层（P25-3 / F11）
 * 远景沉船剪影 + 中景水草 + 近景气泡石/石头；
 * 水草被鱼靠近会"受惊"加大摆动（互动物理）；
 * 整层随巡逻漂移（P25-9 防残影）。
 */
#include <Arduino.h>

void decorInit(void);
void decorTick(void);   // 每帧：画景观层（焦散之后、鱼之前）
