/**
 * @file    pwr.h
 * @brief   电源管理驱动头文件（STOP 模式硬件控制）
 * @details 提供系统 STOP 低功耗模式的硬件序列、按键/充电器唤醒 EXTI 配置、
 *          GPIO 低功耗配置。休眠定时器逻辑与唤醒后外设恢复由应用层
 *          app/app_power 编排，本驱动仅负责硬件操作。
 * @note    依赖：ch32l103.h, key_hal.h, charg_hal.h, bsp_init.h。
 *          不依赖任何 app/ 层头文件（唤醒通知通过回调）。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#ifndef PWR_H
#define PWR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"
#include "key.h"
#include "charg.h"

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  注册按键 STOP 唤醒回调
 * @param  cb  唤醒回调函数指针（由 app/pwr 层注册）
 */
void PWR_SetKeyWakeCallback(void (*cb)(void));

/**
 * @brief  EXTI0 中断初始化（按键唤醒）
 * @details 配置唤醒按键引脚为上拉输入模式，外部中断为下降沿触发
 */
void exti_key_int_init(void);

/**
 * @brief  EXTI0 中断去初始化（按键）
 * @details 禁用 NVIC 和 EXTI 中断线，将按键引脚恢复为上拉输入模式
 */
void exti_key_int_deinit(void);

/**
 * @brief  充电检测 EXTI 中断去初始化
 * @details 禁用 NVIC 和 EXTI 中断线，将充电检测引脚恢复为上拉输入模式
 */
void charg_exti_int_deinit(void);

/**
 * @brief  将所有 GPIO 设置为下拉输入模式
 * @details 为降低休眠功耗，将 GPIOA/B/C/D 所有引脚配置为下拉输入，
 *          同时禁用 SWJ 调试接口
 */
void set_all_gpio_ipd(void);

/**
 * @brief  执行 STOP 模式硬件进入序列
 * @details 关闭指示 LED、ADC 前端，将所有 GPIO 置下拉，切断 USB-PD，
 *          配置按键与充电器 EXTI 唤醒源，最后执行 WFI 进入 STOP。
 *          唤醒后由 app 层 system_sleep_wake_callback 恢复外设。
 */
void pwr_enter_stop_hw(void);

#ifdef __cplusplus
}
#endif
#endif /* PWR_H */
