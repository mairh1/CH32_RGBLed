/**
 * @file    app_state.h
 * @brief   应用层共享状态声明
 * @details 集中管理系统级共享全局状态的 extern 声明与访问函数。
 *          各 app 模块通过本头访问系统状态，避免散落 extern。
 * @note    依赖：stdbool.h, ch32l103.h, fsm.h。仅声明，定义分散在各 app_*.c。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef APP_STATE_H
#define APP_STATE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include "ch32l103.h"
#include "fsm.h"

/* ═══════════════════════════════════════════════════
 *  系统状态枚举
 * ═══════════════════════════════════════════════════ */
/**
 * @brief 系统状态枚举
 * @note  STATE_COUNT 必须等于状态处理函数表长度
 */
typedef enum {
    STATE_IDLE,       /**< 空闲/休眠状态 */
    STATE_ACTIVE,     /**< 工作状态：WS2812 特效运行中 */
    STATE_CHARG,      /**< 充电状态：充电器已插入 */
    STATE_ERROR,      /**< 错误状态 */
    STATE_COUNT       /**< 状态总数（哨兵，须位于末尾） */
} app_state_t;

/**
 * @brief 系统事件枚举
 */
typedef enum {
    EVENT_START,        /**< 启动事件（充电器插入） */
    EVENT_STOP,         /**< 停止事件（充电器移除） */
    EVENT_FAULT,        /**< 故障事件 */
    EVENT_TIMEOUT,      /**< 超时事件 */
    EVENT_SINGLE_CLICK, /**< 按键单击事件 */
    EVENT_DOUBLE_CLICK, /**< 按键双击事件 */
    EVENT_LONG_CLICK    /**< 按键长按事件 */
} app_event_t;

/* ═══════════════════════════════════════════════════
 *  共享状态 extern 声明
 * ═══════════════════════════════════════════════════ */
extern fsm_t g_app_fsm;                /**< 系统主状态机实例 */
extern uint16_t g_system_bat_voltage;  /**< 系统电池电压（mV） */

extern volatile bool g_sleep_wake_flag;                 /**< 休眠唤醒标志位 */
extern volatile FunctionalState g_sleep_timer_switch;   /**< 休眠计时器开关 */
extern volatile uint32_t g_sleep_timer_cnt;    /**< 休眠计数值 */

/* ═══════════════════════════════════════════════════
 *  休眠定时器访问函数（pwr 驱动 ISR 回调使用）
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  休眠定时器 10ms tick 回调
 * @details 由 TIM2 中断（TIM2_RegisterTickCallback）调用，
 *          当休眠计时器开关使能时递增计数
 */
void App_Power_SleepTickIsr(void);

/**
 * @brief  置位休眠唤醒标志（由 pwr/charg 驱动的唤醒回调调用）
 */
void App_Power_NotifyWake(void);

#ifdef __cplusplus
}
#endif
#endif /* APP_STATE_H */
