/**
 * @file led_hal.h
 * @brief LED硬件抽象层头文件
 * @details 封装LED相关的MCU底层GPIO操作，屏蔽硬件差异，
 *          为上层业务逻辑提供统一的硬件访问接口。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#ifndef LED_HAL_H
#define LED_HAL_H

#include "ch32l103.h"
#include <stdbool.h>

/**
 * @defgroup LED_HAL LED硬件抽象层
 * @brief MCU底层GPIO驱动，提供LED硬件初始化和状态控制功能
 * @{
 */

/**
 * @name LED GPIO硬件配置
 * @{
 */
#define LED_GPIO_GROUP          GPIOA               /**< LED GPIO端口组 */
#define LED_GPIO_CLK            RCC_PB2Periph_GPIOA /**< GPIO外设时钟 */
/** @} */

/**
 * @name LED GPIO引脚定义
 * @{
 */
#define LED1_GPIO_PIN           GPIO_Pin_2          /**< LED1 GPIO引脚 */
#define LED2_GPIO_PIN           GPIO_Pin_3          /**< LED2 GPIO引脚 */
#define LED3_GPIO_PIN           GPIO_Pin_4          /**< LED3 GPIO引脚 */
#define LED4_GPIO_PIN           GPIO_Pin_5          /**< LED4 GPIO引脚 */
/** @} */

/**
 * @brief LED硬件数量
 */
#define LED_HW_COUNT            4

/**
 * @brief LED编号枚举
 * @details 定义系统中所有的LED硬件标识，对应PA2-PA5引脚
 */
typedef enum {
    LED_ID_1 = 0,   /**< LED1 (PA2) */
    LED_ID_2,       /**< LED2 (PA3) */
    LED_ID_3,       /**< LED3 (PA4) */
    LED_ID_4        /**< LED4 (PA5) */
} LedId;

/**
 * @brief 初始化LED硬件（GPIO）
 * @details 配置PA2-PA5为推挽输出模式，初始状态全部熄灭（低电平熄灭，高电平点亮）
 */
void LED_HAL_GPIO_Init(void);

/**
 * @brief 硬件层设置单个LED状态
 * @details 通过GPIO寄存器直接控制LED亮灭，无业务逻辑
 *
 * @param led_id LED编号
 * @param state true为点亮，false为熄灭
 */
void LED_HAL_SetState(LedId led_id, bool state);

/** @} */

#endif /* LED_HAL_H */
