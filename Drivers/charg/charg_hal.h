/**
 * @file    charg_hal.h
 * @brief   充电检测硬件抽象层（HAL）头文件
 * @details 基于 CH32L103 的充电器插入/移除检测底层驱动
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#ifndef CHARG_HAL_H
#define CHARG_HAL_H

#include "ch32l103.h"

/** @brief 充电检测 GPIO 时钟 */
#define CHARG_CLOCK         RCC_PB2Periph_GPIOA

/** @brief 充电检测 GPIO 引脚 */
#define CHARG_PIN           GPIO_Pin_7

/** @brief 充电检测 GPIO 端口组 */
#define CHARG_GROUP         GPIOA

/** @brief 充电检测 EXTI 中断线 */
#define CHARG_EXTI_Line     EXTI_Line7

/** @brief 充电检测 EXTI 端口源 */
#define CHARG_PortSource    GPIO_PortSourceGPIOA

/** @brief 充电检测 EXTI 引脚源 */
#define CHARG_PinSource    GPIO_PinSource7

/**
 * @brief  初始化充电检测 GPIO
 * @details 配置 CHARG_PIN 为上拉输入模式（IPU）
 */
void charg_gpio_init(void);

/**
 * @brief  初始化充电检测外部中断（用于 STOP 模式唤醒）
 * @details 配置 EXTI Line7 为下降沿触发中断
 */
void charg_exti_int_init(void);

/**
 * @brief  读取充电检测引脚电平
 * @retval FlagStatus: SET-充电器已移除（高电平）, RESET-充电器已插入（低电平）
 */
FlagStatus charg_gpio_read_pin(void);

#endif /* CHARG_HAL_H */
