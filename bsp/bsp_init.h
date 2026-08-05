/**
 * @file    bsp_init.h
 * @brief   板级总初始化入口
 * @details BSP_Init() 聚合所有外设初始化调用顺序。时钟已在 startup
 *          (system_ch32l103.c) 中配置，本函数负责 NVIC 分组、调试串口、
 *          TIM2、按键、充电、ADC、LED、WS2812 等板级外设初始化。
 *          TIM2 在应用回调注册后由 BSP_Start() 单独启动。
 * @note    依赖：ch32l103.h, debug.h。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#ifndef BSP_INIT_H
#define BSP_INIT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"

/** @brief BSP 初始化/恢复状态 */
typedef enum {
    BSP_STATUS_OK = 0,
    BSP_STATUS_CLOCK_MISMATCH,
    BSP_STATUS_ADC_TIMEOUT,
    BSP_STATUS_WS2812_TIMEOUT
} bsp_status_t;

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  板级总初始化
 * @details 配置 NVIC 优先级分组、更新系统时钟、初始化调试串口与全部
 *          板级外设，但不启动系统心跳。
 * @retval BSP_STATUS_OK 初始化成功
 * @retval 其他值 初始化失败，后续外设不会继续启动
 */
bsp_status_t BSP_Init(void);

/**
 * @brief  启动板级运行时外设
 * @details 在应用层完成 tick 与唤醒回调注册后启动 TIM2 10ms 心跳。
 */
void BSP_Start(void);

/**
 * @brief  STOP 唤醒后的板级外设恢复
 * @details 在线程上下文恢复系统时钟，重建 STOP 模式失效的板级外设，
 *          并在全部成功后恢复 TIM2 10ms 心跳。
 * @retval BSP_STATUS_OK 恢复成功
 * @retval 其他值 恢复失败，TIM2 不会启动
 */
bsp_status_t BSP_RestoreAfterStop(void);

#ifdef __cplusplus
}
#endif
#endif /* BSP_INIT_H */
