/**
 * @file    tim.h
 * @brief   定时器2相关函数声明及配置
 */

#ifndef TIM_H
#define TIM_H

#include "main.h"

/**
 * @brief  TIM2 定时器中断初始化
 * @param  arr  自动重装载值
 * @param  psc  预分频系数
 */
void tim2_int_init(uint16_t arr, uint16_t psc);

/**
 * @brief  TIM2 中断服务函数
 * @note   由硬件自动调用，用户不应直接调用此函数
 */
void TIM2_IRQHandler(void);

#endif /* TIM_H */
