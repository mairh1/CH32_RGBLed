/**
 * @file    tim.h
 * @brief   TIM2 系统心跳驱动接口
 * @details TIM2 提供 10ms 心跳。配置与启动分离，确保应用层回调完成注册后
 *          才允许产生中断。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef TIM_H
#define TIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "ch32l103.h"

/**
 * @brief  配置 TIM2 更新中断但不启动计数器
 * @param  period: 自动重装载值，必须非零
 * @param  prescaler: 预分频值，必须非零
 */
void TIM2_Config(uint16_t period, uint16_t prescaler);

/**
 * @brief  启动已配置的 TIM2 更新中断
 */
void TIM2_Start(void);

/**
 * @brief  注册应用层 10ms tick 回调
 * @param  callback: 回调函数；传入 NULL 时取消注册
 */
void TIM2_RegisterTickCallback(void (*callback)(void));

/**
 * @brief  TIM2 中断服务函数
 * @note   由硬件向量表调用，应用层不得直接调用。
 */
void TIM2_IRQHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* TIM_H */
