/**
 * @file key_hal.h
 * @brief 按键硬件抽象层头文件
 * @details 封装按键相关的MCU底层GPIO操作，屏蔽硬件差异，
 *          为上层业务逻辑提供统一的硬件访问接口。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#ifndef KEY_HAL_H
#define KEY_HAL_H

#include "ch32l103.h"
#include <stdbool.h>

/**
 * @defgroup KEY_HAL 按键硬件抽象层
 * @brief MCU底层GPIO驱动，提供按键硬件初始化和电平读取功能
 * @{
 */

/**
 * @name 按键GPIO硬件配置
 * @{
 */
#define KEY_GPIO_GROUP          GPIOB           /**< 按键GPIO端口组 */
#define KEY_GPIO_CLK            RCC_PB2Periph_GPIOB /**< GPIO外设时钟 */
#define KEY_GPIO_PIN            GPIO_Pin_0      /**< 按键GPIO引脚 */
/** @} */

/**
 * @name 按键EXTI中断配置（备用）
 * @{
 */
#define KEY_EXTI_LINE           EXTI_Line0      /**< 外部中断线 */
#define KEY_EXTI_LINE_IRQn      EXTI0_IRQn      /**< 外部中断线中断向量号 */
#define KEY_PORT_SOURCE         GPIO_PortSourceGPIOB /**< 端口源 */
#define KEY_PIN_SOURCE          GPIO_PinSource0 /**< 引脚源 */
/** @} */

/**
 * @brief 按键GPIO引脚电平值
 */
typedef enum {
    KEY_LEVEL_RELEASED = 1,     /**< 按键释放（高电平） */
    KEY_LEVEL_PRESSED  = 0      /**< 按键按下（低电平） */
} KEY_Level_t;

/**
 * @brief 初始化按键硬件（GPIO）
 * @details 配置按键GPIO引脚为上拉输入模式，使能外设时钟
 */
void KEY_HAL_GPIO_Init(void);

/**
 * @brief 读取按键GPIO电平
 * @details 读取指定按键ID对应的GPIO引脚电平状态
 * @param button_id 按键ID标识
 * @return 0: 按键按下(active电平), 1: 按键释放(inactive电平)
 */
uint8_t KEY_HAL_ReadLevel(uint8_t button_id);

/** @} */

#endif /* KEY_HAL_H */
