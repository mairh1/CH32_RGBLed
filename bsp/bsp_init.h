/**
 * @file    bsp_init.h
 * @brief   板级总初始化入口
 * @details BSP_Init() 聚合所有外设初始化调用顺序。时钟已在 startup
 *          (system_ch32l103.c) 中配置，本函数负责 NVIC 分组、调试串口、
 *          TIM2、按键、充电、ADC、LED、WS2812 等板级外设初始化。
 *          该函数须幂等，可被 STOP 唤醒恢复复用。
 * @note    依赖：ch32l103.h, debug.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#ifndef BSP_INIT_H
#define BSP_INIT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  板级总初始化
 * @details 配置 NVIC 优先级分组、更新系统时钟、初始化调试串口与全部
 *          板级外设。可重复调用（STOP 唤醒后复用）。
 */
void BSP_Init(void);

#ifdef __cplusplus
}
#endif
#endif /* BSP_INIT_H */
