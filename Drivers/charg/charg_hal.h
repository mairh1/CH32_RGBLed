/**
 * @file    charg_hal.h
 * @brief   充电检测硬件抽象层（HAL）头文件
 * @details 基于 CH32L103 的充电器插入/移除检测底层驱动，包含：
 *          - GPIO 引脚/端口/时钟宏定义
 *          - EXTI 外部中断配置宏定义
 *          - 底层硬件操作接口声明
 *          本文件不包含任何业务逻辑（如状态机、电量显示、FSM事件分发等）。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 * @copyright Copyright (c) 2026
 *
 * @par 架构说明
 *      本文件属于 HAL（硬件抽象层），仅负责：
 *      - GPIO 初始化和引脚电平读取
 *      - EXTI 外部中断配置（充电器插入唤醒）
 *      - 中断服务例程（ISR）
 *      所有业务逻辑（状态检测、FSM事件触发、LED控制等）由上层 charg.h / charg.c 实现。
 */

#ifndef CHARG_HAL_H
#define CHARG_HAL_H

#include "ch32l103.h"

/*============================================================================*/
/*                              宏定义配置区域                                  */
/*============================================================================*/

/**
 * @defgroup CHARG_HAL_Config  充电检测HAL配置宏定义
 * @brief    充电检测硬件引脚和外设配置参数
 * @{
 */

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

/** @} */

/*============================================================================*/
/*                          HAL函数声明区域                                    */
/*============================================================================*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  初始化充电检测 GPIO
 * @param  无
 * @retval 无
 * @note   配置 CHARG_PIN 为上拉输入模式（IPU）。
 *         充电器未插入时引脚为高电平（上拉），插入后拉低。
 *         调用前需确保系统时钟已配置完成。
 * @code
 *         CHARG_GPIO_Init();
 * @endcode
 */
void CHARG_GPIO_Init(void);

/**
 * @brief  初始化充电检测外部中断（用于STOP模式唤醒）
 * @param  无
 * @retval 无
 * @note   完整的EXTI中断初始化流程：
 *         1. 使能 AFIO 和 CHARG GPIO 时钟
 *         2. 配置 CHARG_PIN 为上拉输入
 *         3. 配置 EXTI Line7 为下降沿触发中断
 *         4. 配置 NVIC 中断优先级并使能
 *         充电器插入时引脚电平由高变低，触发下降沿中断唤醒 MCU。
 * @warning 初始化前需确保系统时钟已配置完成
 * @code
 *         EXTI_CHARG_INT_Init();
 * @endcode
 */
void EXTI_CHARG_INT_Init(void);

/**
 * @brief  读取充电检测引脚电平
 * @param  无
 * @retval FlagStatus: SET-充电器已移除（高电平）, RESET-充电器已插入（低电平）
 * @note   封装 GPIO_ReadInputDataBit，为上层业务逻辑提供统一的引脚读取接口。
 *         通过此接口隔离上层代码与具体的 GPIO 寄存器操作。
 * @code
 *         if (CHARG_GPIO_ReadPin() == RESET) {
 *             // 充电器已插入
 *         }
 * @endcode
 */
FlagStatus CHARG_GPIO_ReadPin(void);

#ifdef __cplusplus
}
#endif

#endif /* CHARG_HAL_H */
