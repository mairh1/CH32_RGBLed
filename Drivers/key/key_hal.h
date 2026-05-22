/**
 * @file    key_hal.h
 * @brief   按键硬件抽象层头文件
 * @details 封装按键相关的 MCU 底层 GPIO 操作，屏蔽硬件差异，
 *          为上层业务逻辑提供统一的硬件访问接口。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#ifndef KEY_HAL_H
#define KEY_HAL_H

#include "ch32l103.h"
#include <stdbool.h>

/**
 * @defgroup KEY_HAL  按键硬件抽象层
 * @brief   MCU 底层 GPIO 驱动
 * @{
 */

/** @brief 按键 GPIO 端口组 */
#define KEY_GPIO_GROUP          GPIOB
/** @brief 按键 GPIO 外设时钟 */
#define KEY_GPIO_CLK            RCC_PB2Periph_GPIOB
/** @brief 按键 GPIO 引脚 */
#define KEY_GPIO_PIN            GPIO_Pin_0

/** @brief 按键外部中断线 */
#define KEY_EXTI_LINE           EXTI_Line0
/** @brief 按键外部中断向量号 */
#define KEY_EXTI_LINE_IRQn      EXTI0_IRQn
/** @brief 按键端口源 */
#define KEY_PORT_SOURCE         GPIO_PortSourceGPIOB
/** @brief 按键引脚源 */
#define KEY_PIN_SOURCE          GPIO_PinSource0

/**
 * @brief 按键 GPIO 引脚电平值
 */
typedef enum {
    KEY_LEVEL_RELEASED = 1,   /**< 按键释放（高电平） */
    KEY_LEVEL_PRESSED  = 0    /**< 按键按下（低电平） */
} key_level_t;

/**
 * @brief  初始化按键硬件（GPIO）
 * @details 配置按键 GPIO 引脚为上拉输入模式，使能外设时钟
 */
void key_hal_gpio_init(void);

/**
 * @brief  读取按键 GPIO 电平
 * @param  button_id  按键 ID 标识
 * @retval 0: 按键按下(active电平), 1: 按键释放(inactive电平)
 */
uint8_t key_hal_read_level(uint8_t button_id);

/** @} */

#endif /* KEY_HAL_H */
