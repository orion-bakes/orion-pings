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

// ========== Phase 2：配色 / 动画 / 交互 ==========
#define CYBER_PALETTE_FADE_MS     900     // 配色切换渐变时长
#define CYBER_FISH_COUNT          7       // 鱼的数量
#define CYBER_FISH_SCARE_MS       1500    // 短按：受惊四散持续
#define CYBER_FISH_GATHER_MS      3000    // 短按：好奇聚拢持续
#define CYBER_GESTURE_SHORT_MS    300     // 手势：短按时长上限
#define CYBER_GESTURE_DOUBLE_MS   400     // 手势：双击两次按压最大间隔
#define CYBER_GESTURE_LONG_MS     1000    // 手势：长按判定阈值
#define CYBER_TOUCH_DELTA_MIN     8       // 触摸判定最小偏差（实物不灵敏就调小）
#define CYBER_FIREWORK_PARTICLES  50      // 单朵烟花粒子数
#define CYBER_BUBBLE_STREAM_MS    3000    // 长按：冒泡持续时长
#define CYBER_BUBBLE_SPAWN_MS     150     // 冒泡间隔
#define CYBER_LIGHT_SAMPLE_MS     500     // 光敏采样节拍
#define CYBER_DIM_STEP_MS         50      // 背光平滑斜坡步进周期
#define CYBER_DIM_STEP_SIZE       5       // 每步亮度变化量

// ========== Phase 2.5：增强功能参数 ==========
#define CYBER_NET_STA_TIMEOUT_MS  15000     // STA 连家里路由器的超时
#define CYBER_WDT_TIMEOUT_MS      10000     // 看门狗超时（主循环卡死 10 秒自动重启）
#define CYBER_WEATHER_REFRESH_MS  1800000UL // 天气刷新间隔（30 分钟）
#define CYBER_CALIB_WINDOW_MS     12000     // 触摸校准窗口
#define CYBER_MORSE_ON_OFFSET     14        // 摩斯"亮"时背光增量
#define CYBER_MORSE_OFF_OFFSET    5         // 摩斯"暗"时背光减量
#define CYBER_MORSE_MIN_DUTY      80        // 背光低于此值不玩摩斯（看不见）
#define CYBER_HEARTBEAT_PERIOD_MS 4000      // 就寝心跳呼吸周期

// ========== Wi-Fi 凭据（不入库！）==========
// 正式值放 config_secret.h（已被 .gitignore 忽略）；
// 该文件不存在时自动退回 example 模板，保证工程总能编译。
#if __has_include("config_secret.h")
  #include "config_secret.h"
#else
  #include "config_secret.example.h"
#endif
