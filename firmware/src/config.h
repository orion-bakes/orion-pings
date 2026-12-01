#pragma once
/* config.h —— 全项目引脚与参数总账本（P1-4）
 * 规矩（AGENTS.md 规范 5）：所有引脚号 / 阈值 / 周期只能写在这里，
 * 业务代码一律使用下面的宏名，禁止出现裸数字。
 * 改动引脚时必须三处同步：本文件 + docs/pinout.md + SPEC.md 第 3 节。
 */

// ========== 串口 ==========
#define CYBER_SERIAL_BAUD         115200  // USB 串口打印波特率

// ========== 屏幕 ST7789（1.54" 240×240，8P SPI）==========
#define CYBER_TFT_SCLK            12      // SPI 时钟
#define CYBER_TFT_MOSI            11      // SPI 数据
#define CYBER_TFT_CS              10      // 片选
#define CYBER_TFT_DC              13      // 数据/命令选择
#define CYBER_TFT_RST             14      // 复位
#define CYBER_TFT_BLK             21      // 背光（PWM 调光）
#define CYBER_TFT_SPI_FREQ        40000000 // 40MHz；实物花屏就降到 26666666
#define CYBER_TFT_WIDTH           240
#define CYBER_TFT_HEIGHT          240

// ========== 背光亮度（0~255）==========
#define CYBER_BACKLIGHT_DAY       255     // 日间高亮
#define CYBER_BACKLIGHT_NIGHT     40      // 深海模式暗光（P2-9 使用）

// ========== 触摸（心形焊盘）==========
#define CYBER_TOUCH_PAD           1       // GPIO1 = TOUCH1（需求指定）
// 动态基线校准周期（P2-3 使用）
#define CYBER_TOUCH_BASELINE_MS   2000    // 每 2 秒校准

// ========== 光敏（深海休眠模式，P2-9 使用）==========
#define CYBER_LIGHT_ADC           2       // GPIO2（需求指定）
#define CYBER_LIGHT_DIM_THRESH    800     // 低于此值持续满 5s → 入深海模式
#define CYBER_LIGHT_BRIGHT_THRESH 1300    // 高于此值持续满 5s → 回日间模式
#define CYBER_LIGHT_DEBOUNCE_MS   5000    // 5 秒延时防抖

// ========== 主循环节拍 ==========
#define CYBER_FRAME_INTERVAL_MS   33      // 目标 ~30fps
#define CYBER_SENSOR_PRINT_MS     200     // 传感器串口打印周期

// ========== 网页控制端 ==========
#define CYBER_WEB_PORT            80

// ========== Wi-Fi 凭据（不入库！）==========
// 正式值放 config_secret.h（已被 .gitignore 忽略）；
// 该文件不存在时自动退回 example 模板，保证工程总能编译。
#if __has_include("config_secret.h")
  #include "config_secret.h"
#else
  #include "config_secret.example.h"
#endif
