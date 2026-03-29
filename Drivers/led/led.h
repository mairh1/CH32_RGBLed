/**
 * @file led.h
 * @brief LED控制模块头文件
 * @author
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#ifndef LED_H
#define LED_H

#include "main.h"

// LED数量定义
#define LED_COUNT 4

// LED编号枚举
typedef enum {
    LED_ID_1 = 0,
    LED_ID_2,
    LED_ID_3,
    LED_ID_4
} LedId;

// LED状态枚举
typedef enum {
    LED_STATE_OFF = 0,      ///< LED关闭状态
    LED_STATE_ON,           ///< LED常亮状态
    LED_STATE_BLINKING      ///< LED闪烁状态
} LedState;

/**
 * @brief LED句柄结构体
 * @note 存储单个LED的状态、计时器和控制参数
 */
typedef struct {
    LedState state;               ///< 当前状态
    uint32_t on_timestamp;        ///< 开启时的时间戳（10ms tick数）
    uint32_t on_duration;         ///< 开启持续时间(ms)，仅auto_off时有效
    bool auto_off_enabled;        ///< 自动关闭使能标志
    uint32_t blink_interval;      ///< 闪烁周期(ms)
    uint32_t blink_toggle_ts;     ///< 上次切换时间戳（10ms tick数）
    bool blink_state;             ///< 闪烁当前亮灭状态
    uint16_t blink_count_target;  ///< 目标闪烁次数（0表示无限闪烁）
    uint16_t blink_count_current; ///< 当前已完成的完整闪烁次数
} LedHandle;

/**
 * @brief 多LED管理器结构体
 * @note 包含所有LED的句柄数组
 */
typedef struct {
    LedHandle leds[LED_COUNT];    ///< LED句柄数组
} MultiLedManager;

extern MultiLedManager led_manager;        ///< LED管理器实例
extern volatile uint32_t led_system_tick;  ///< 10ms系统时钟

// LED硬件接口初始化（GPIO等）
void LED_Init(void);

// LED软件管理器初始化
void MultiLed_Init(void);

// LED状态机处理函数（需在10ms中断中调用）
void MultiLed_Process(void);

// LED控制接口
void MultiLed_On(LedId id);                     ///< 点亮LED（常亮）
void MultiLed_Off(LedId id);                    ///< 熄灭LED
void MultiLed_OnFor(LedId id, uint32_t duration_ms); ///< 点亮LED并定时关闭
void MultiLed_Blink(LedId id, uint32_t period_ms);   ///< 设置LED无限闪烁
void MultiLed_BlinkTimes(LedId id, uint32_t period_ms, uint16_t times); ///< 设置LED闪烁指定次数后关闭

#endif /* LED_H */
