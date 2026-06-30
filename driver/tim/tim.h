/**
 * @file    tim.h
 * @brief   定时器2 驱动头文件
 * @details TIM2 作为系统 10ms 心跳定时器，中断内驱动按键扫描、LED 计数、
 *          充电采样、休眠计时与 WS2812 特效 tick。各模块的 tick 回调由
 *          TIM2_IRQHandler 统一调用。
 * @note    依赖：ch32l103.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#ifndef TIM_H
#define TIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  TIM2 定时器中断初始化
 * @param  arr  自动重装载值（决定定时周期）
 * @param  psc  预分频系数（决定定时器时钟频率）
 * @details 定时周期 T = (arr * psc) / TIM_CLK
 */
void tim2_int_init(uint16_t arr, uint16_t psc);

/**
 * @brief  注册应用层 10ms tick 回调
 * @param  cb  回调函数指针（由 app/app_power 注册，用于休眠计时等）
 */
void tim_register_tick_callback(void (*cb)(void));

/**
 * @brief  TIM2 中断服务函数
 * @note   由硬件自动调用，用户不应直接调用此函数
 */
void TIM2_IRQHandler(void);

#ifdef __cplusplus
}
#endif
#endif /* TIM_H */
