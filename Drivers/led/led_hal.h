/**
 * @file    led_hal.h
 * @brief   LED 硬件抽象层头文件
 * @details 封装 LED 相关的 MCU 底层 GPIO 操作，屏蔽硬件差异，
 *          为上层业务逻辑提供统一的硬件访问接口。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#ifndef LED_HAL_H
#define LED_HAL_H

#include "ch32l103.h"
#include <stdbool.h>

/**
 * @defgroup LED_HAL  LED 硬件抽象层
 * @brief   MCU 底层 GPIO 驱动
 * @{
 */

/** @brief LED GPIO 端口组 */
#define LED_GPIO_GROUP          GPIOA
/** @brief LED GPIO 外设时钟 */
#define LED_GPIO_CLK            RCC_PB2Periph_GPIOA

/** @brief LED1 GPIO 引脚 */
#define LED1_GPIO_PIN           GPIO_Pin_2
/** @brief LED2 GPIO 引脚 */
#define LED2_GPIO_PIN           GPIO_Pin_3
/** @brief LED3 GPIO 引脚 */
#define LED3_GPIO_PIN           GPIO_Pin_4
/** @brief LED4 GPIO 引脚 */
#define LED4_GPIO_PIN           GPIO_Pin_5

/** @brief LED 硬件数量 */
#define LED_HW_COUNT            4

/**
 * @brief LED 编号枚举
 */
typedef enum {
    LED_ID_1 = 0,   /**< LED1 (PA2) */
    LED_ID_2,       /**< LED2 (PA3) */
    LED_ID_3,       /**< LED3 (PA4) */
    LED_ID_4        /**< LED4 (PA5) */
} LedId;

/**
 * @brief  初始化 LED 硬件（GPIO）
 * @details 配置 PA2-PA5 为推挽输出模式，初始状态全部熄灭
 */
void led_hal_gpio_init(void);

/**
 * @brief  硬件层设置单个 LED 状态
 * @param  led_id  LED 编号
 * @param  state   true 为点亮，false 为熄灭
 */
void led_hal_set_state(LedId led_id, bool state);

/** @} */

#endif /* LED_HAL_H */
