/**
 * @file    led.h
 * @brief   LED 驱动头文件
 * @details 基于状态机实现 LED 多种显示模式的管理，包含：
 *          - 硬件抽象层（GPIO 初始化和状态控制）
 *          - 常亮、定时关闭、无限闪烁、指定次数闪烁
 * @note    依赖：ch32l103.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef LED_H
#define LED_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"
#include <stdbool.h>

/* ═══════════════════════════════════════════════════
 *  GPIO 配置宏
 * ═══════════════════════════════════════════════════ */
#define LED_GPIO_GROUP          GPIOA               /**< LED GPIO 端口组 */
#define LED_GPIO_CLK            RCC_PB2Periph_GPIOA /**< LED GPIO 外设时钟 */

#define LED1_GPIO_PIN           GPIO_Pin_2          /**< LED1 GPIO 引脚 */
#define LED2_GPIO_PIN           GPIO_Pin_3          /**< LED2 GPIO 引脚 */
#define LED3_GPIO_PIN           GPIO_Pin_4          /**< LED3 GPIO 引脚 */
#define LED4_GPIO_PIN           GPIO_Pin_5          /**< LED4 GPIO 引脚 */

/* ═══════════════════════════════════════════════════
 *  常量与类型
 * ═══════════════════════════════════════════════════ */
#define LED_HW_COUNT            4                   /**< LED 硬件数量 */
#define LED_COUNT               LED_HW_COUNT        /**< LED 数量（别名） */

/**
 * @brief LED 编号枚举
 */
typedef enum {
    LED_ID_1 = 0,   /**< LED1 (PA2) */
    LED_ID_2,       /**< LED2 (PA3) */
    LED_ID_3,       /**< LED3 (PA4) */
    LED_ID_4        /**< LED4 (PA5) */
} LedId;

/** @brief LED 状态枚举 */
typedef enum {
    LED_STATE_OFF = 0,      /**< LED 关闭状态 */
    LED_STATE_ON,           /**< LED 常亮状态 */
    LED_STATE_BLINKING      /**< LED 闪烁状态 */
} led_state_t;

/** @brief LED 句柄结构体 */
typedef struct {
    led_state_t state;              /**< 当前状态 */
    uint32_t on_timestamp;          /**< 开启时的时间戳（10ms tick 数） */
    uint32_t on_duration;           /**< 开启持续时间(ms)，仅 auto_off 时有效 */
    bool auto_off_enabled;          /**< 自动关闭使能标志 */
    uint32_t blink_interval;        /**< 闪烁周期(ms) */
    uint32_t blink_toggle_ts;       /**< 上次切换时间戳（10ms tick 数） */
    bool blink_state;               /**< 闪烁当前亮灭状态 */
    uint16_t blink_count_target;    /**< 目标闪烁次数（0 表示无限闪烁） */
    uint16_t blink_count_current;   /**< 当前已完成的完整闪烁次数 */
} led_handle_t;

/** @brief 多 LED 管理器结构体 */
typedef struct {
    led_handle_t leds[LED_COUNT];   /**< LED 句柄数组 */
} multi_led_manager_t;

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/* --- 硬件抽象层 --- */

/**
 * @brief  初始化 LED 硬件（GPIO）
 * @details 配置 PA2-PA5 为推挽输出模式，初始状态全部熄灭
 */
void LED_GpioInit(void);

/**
 * @brief  硬件层设置单个 LED 状态
 * @param  led_id  LED 编号
 * @param  state   true 为点亮，false 为熄灭
 */
void LED_SetHwState(LedId led_id, bool state);

/* --- LED 状态机管理 --- */

/**
 * @brief  LED 软件管理器初始化
 * @details 初始化 LED 硬件并将所有 LED 重置为关闭状态
 */
void LED_Init(void);

/**
 * @brief  LED 状态机处理函数
 * @details 需定期调用（建议每 10ms 一次，由主循环驱动）
 */
void LED_Process(void);

/**
 * @brief  10ms 系统时钟中断回调
 * @details 由 TIM2 中断调用，递增内部 tick 计数
 */
void LED_TickIsr(void);

/**
 * @brief  获取当前 LED 系统 tick 值
 * @retval 10ms tick 计数
 */
uint32_t LED_GetTick(void);

/**
 * @brief  点亮 LED（常亮模式）
 * @param  id  LED 编号
 */
void LED_On(LedId id);

/**
 * @brief  熄灭 LED
 * @param  id  LED 编号
 */
void LED_Off(LedId id);

/**
 * @brief  点亮 LED 并在指定时间后自动关闭
 * @param  id           LED 编号
 * @param  duration_ms  持续时间（毫秒）
 */
void LED_OnFor(LedId id, uint32_t duration_ms);

/**
 * @brief  设置 LED 无限闪烁
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 */
void LED_Blink(LedId id, uint32_t period_ms);

/**
 * @brief  设置 LED 闪烁指定次数后自动熄灭
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 * @param  times      闪烁次数
 */
void LED_BlinkTimes(LedId id, uint32_t period_ms, uint16_t times);

#ifdef __cplusplus
}
#endif
#endif /* LED_H */
