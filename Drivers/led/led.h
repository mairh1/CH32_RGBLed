/**
 * @file    led.h
 * @brief   LED 业务逻辑层头文件
 * @details 基于状态机实现 LED 多种显示模式的管理，包括常亮、定时关闭、
 *          无限闪烁、指定次数闪烁等。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#ifndef LED_H
#define LED_H

#include "led_hal.h"

/**
 * @defgroup LED_APP  LED 业务逻辑层
 * @brief   LED 状态机管理、定时控制与闪烁逻辑
 * @{
 */

/** @brief LED 数量定义 */
#define LED_COUNT           LED_HW_COUNT

/**
 * @brief LED 状态枚举
 */
typedef enum {
    LED_STATE_OFF = 0,      /**< LED 关闭状态 */
    LED_STATE_ON,           /**< LED 常亮状态 */
    LED_STATE_BLINKING      /**< LED 闪烁状态 */
} led_state_t;

/**
 * @brief LED 句柄结构体
 */
typedef struct {
    led_state_t state;              /**< 当前状态 */
    uint32_t on_timestamp;          /**< 开启时的时间戳（10ms tick数） */
    uint32_t on_duration;           /**< 开启持续时间(ms)，仅 auto_off 时有效 */
    bool auto_off_enabled;          /**< 自动关闭使能标志 */
    uint32_t blink_interval;        /**< 闪烁周期(ms) */
    uint32_t blink_toggle_ts;       /**< 上次切换时间戳（10ms tick数） */
    bool blink_state;               /**< 闪烁当前亮灭状态 */
    uint16_t blink_count_target;    /**< 目标闪烁次数（0表示无限闪烁） */
    uint16_t blink_count_current;   /**< 当前已完成的完整闪烁次数 */
} led_handle_t;

/**
 * @brief 多 LED 管理器结构体
 */
typedef struct {
    led_handle_t leds[LED_COUNT];   /**< LED 句柄数组 */
} multi_led_manager_t;

/** @brief LED 管理器实例 */
extern multi_led_manager_t led_manager;

/** @brief 10ms 系统时钟，需由定时器中断递增 */
extern volatile uint32_t led_system_tick;

/**
 * @brief  LED 软件管理器初始化
 * @details 初始化 LED 硬件并将所有 LED 重置为关闭状态
 */
void multi_led_init(void);

/**
 * @brief  LED 状态机处理函数
 * @details 需定期调用（建议每 10ms 一次）
 */
void multi_led_process(void);

/**
 * @brief  点亮 LED（常亮模式）
 * @param  id  LED 编号
 */
void multi_led_on(LedId id);

/**
 * @brief  熄灭 LED
 * @param  id  LED 编号
 */
void multi_led_off(LedId id);

/**
 * @brief  点亮 LED 并在指定时间后自动关闭
 * @param  id           LED 编号
 * @param  duration_ms  持续时间（毫秒）
 */
void multi_led_on_for(LedId id, uint32_t duration_ms);

/**
 * @brief  设置 LED 无限闪烁
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 */
void multi_led_blink(LedId id, uint32_t period_ms);

/**
 * @brief  设置 LED 闪烁指定次数后自动熄灭
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 * @param  times      闪烁次数
 */
void multi_led_blink_times(LedId id, uint32_t period_ms, uint16_t times);

/** @} */

#endif /* LED_H */
