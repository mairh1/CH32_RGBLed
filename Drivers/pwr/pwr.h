/**
 * @file    pwr.h
 * @brief   电源管理模块头文件（休眠/唤醒控制）
 * @details 提供系统休眠模式控制、按键唤醒中断配置、唤醒后恢复处理
 *          以及 GPIO 低功耗配置等功能。与 LED 显示模块解耦，
 *          电量显示功能移至 led_display.h 管理。
 * @author  Maiooo
 * @version 1.1
 * @date    2026-05-14
 */

#ifndef PWR_H
#define PWR_H

#include "main.h"

/**
 * @defgroup PWR_MGMT  电源管理模块
 * @brief   系统休眠/唤醒控制、低功耗模式配置与中断管理
 * @{
 */

/**
 * @brief 休眠定时器阈值
 * @details 休眠定时时间 = 10ms(TIM2中断周期) * 500 = 5秒
 */
#define SLEEP_TIMER     (10 * 100)

/**
 * @name 全局休眠控制变量
 * @{
 */
extern bool             sleep_wake_flag;          /**< 休眠唤醒标志位 */
extern FunctionalState  sleep_timer_switch_flag;  /**< 休眠计时器开关标志 */
extern uint32_t         sleep_timer_cnt;          /**< 休眠计数值 */
/** @} */

/**
 * @brief  EXTI0 中断初始化（按键唤醒）
 * @details 配置唤醒按键引脚为上拉输入模式，外部中断为下降沿触发
 */
void exti_key_int_init(void);

/**
 * @brief  EXTI0 中断去初始化
 * @details 将按键引脚恢复为上拉输入模式，关闭外部中断功能
 */
void exti_key_int_deinit(void);

/**
 * @brief  进入 STOP 休眠模式
 * @details 根据系统当前状态控制休眠计时器，超时后进入 STOP 低功耗模式
 */
void system_enter_stop_mode(void);

/**
 * @brief  休眠唤醒回调函数
 * @details 处理唤醒后的系统恢复工作
 */
void system_sleep_wake_callback(void);

/**
 * @brief  将所有 GPIO 设置为下拉输入模式
 * @details 为降低休眠功耗，将所有 GPIO 配置为下拉输入模式
 */
void set_all_gpio_ipd(void);

/** @} */

#endif /* PWR_H */
