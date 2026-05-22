/**
 * @file    ws2812_hal.h
 * @brief   WS2812 LED 驱动 HAL 头文件
 * @version 1.0
 * @date    2024-01-15
 */

#ifndef WS2812_HAL_H
#define WS2812_HAL_H

#include "ch32l103.h"

/** @brief 数据引脚 */
#define WS2812_DATA_PIN        GPIO_Pin_8
/** @brief 数据端口 */
#define WS2812_DATA_PORT       GPIOA
/** @brief 使用的定时器 */
#define WS2812_TIM             TIM1

/** @brief 电源控制引脚 */
#define WS2812_POWER_PIN       GPIO_Pin_6
/** @brief 电源控制端口 */
#define WS2812_POWER_PORT      GPIOA

/**
 * @brief  GPIO 初始化
 */
void ws2812_gpio_init(void);

/**
 * @brief  定时器初始化
 */
void ws2812_tim_init(void);

/**
 * @brief  DMA 初始化
 */
void ws2812_dma_init(void);

/**
 * @brief  关闭 WS2812 电源
 */
void ws2812_power_off(void);

/**
 * @brief  打开 WS2812 电源
 */
void ws2812_power_on(void);

#endif /* WS2812_HAL_H */
