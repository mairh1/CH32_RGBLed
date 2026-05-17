/**
 * @file ws2812_hal.h
 * @brief WS2812 LED驱动头文件
 * @version 1.0
 * @date 2024-01-15
 * 
 * @copyright Copyright (c) 2024
 */

#ifndef WS2812_HAL_H
#define WS2812_HAL_H

#include "ch32l103.h"

/* 硬件配置 --------------------------------------------------------------*/

/**
 * @brief WS2812硬件引脚及外设配置
 * @note 根据实际硬件连接调整引脚定义
 */
#define WS2812_DATA_PIN        GPIO_Pin_8  /**< 数据引脚           */
#define WS2812_DATA_PORT       GPIOA       /**< 数据端口           */
#define WS2812_TIM             TIM1        /**< 使用的定时器       */

#define WS2812_POWER_PIN       GPIO_Pin_6  /**< 电源控制引脚       */
#define WS2812_POWER_PORT      GPIOA       /**< 电源控制端口       */

/* 硬件初始化函数声明 ----------------------------------------------------*/

/**
 * @brief GPIO初始化
 */
void WS2812_GPIO_Init(void);

/**
 * @brief 定时器初始化
 */
void WS2812_TIM_Init(void);

/**
 * @brief DMA初始化
 */
void WS2812_DMA_Init(void);

/**
 * @brief 关闭WS2812电源
 */
void WS2812_PowerOff(void);

/**
 * @brief 打开WS2812电源
 */
void WS2812_PowerOn(void);

#endif /* WS2812_HAL_H */
