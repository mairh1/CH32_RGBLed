/**
 * @file    bsp_pinmap.h
 * @brief   全板引脚映射宏（统一管理）
 * @details 集中声明本板所有外设引脚分配，作为引脚分配的权威参考。
 *          各驱动 HAL 头文件保留各自的引脚宏以保证自包含可移植；
 *          本文件用于交叉核对与文档生成（Doc/pinmap.md）。
 * @note    修改引脚分配后须同步更新对应驱动 HAL 头与 Doc/pinmap.md。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#ifndef BSP_PINMAP_H
#define BSP_PINMAP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"

/* ═══════════════════════════════════════════════════
 *  电池电压采样
 *  PA1  ADC1_CH1  模拟输入（经 2:1 分压）
 *  PA10 ADC EN    推挽输出，高有效，控制采样前端
 * ═══════════════════════════════════════════════════ */
#define BOARD_BAT_ADC_PORT          GPIOA
#define BOARD_BAT_ADC_PIN           GPIO_Pin_1
#define BOARD_BAT_ADC_CHANNEL       ADC_Channel_1
#define BOARD_BAT_EN_PORT           GPIOA
#define BOARD_BAT_EN_PIN            GPIO_Pin_10

/* ═══════════════════════════════════════════════════
 *  4 颗指示 LED（电量条）
 *  PA2 LED1, PA3 LED2, PA4 LED3, PA5 LED4（推挽输出）
 * ═══════════════════════════════════════════════════ */
#define BOARD_LED_PORT              GPIOA
#define BOARD_LED1_PIN              GPIO_Pin_2
#define BOARD_LED2_PIN              GPIO_Pin_3
#define BOARD_LED3_PIN              GPIO_Pin_4
#define BOARD_LED4_PIN              GPIO_Pin_5

/* ═══════════════════════════════════════════════════
 *  按键
 *  PB0 上拉输入，低有效，复用为 STOP 唤醒 EXTI0
 * ═══════════════════════════════════════════════════ */
#define BOARD_KEY_PORT              GPIOB
#define BOARD_KEY_PIN               GPIO_Pin_0

/* ═══════════════════════════════════════════════════
 *  充电器检测
 *  PA7 上拉输入，低有效（充电器插入拉低），复用为 STOP 唤醒 EXTI7
 * ═══════════════════════════════════════════════════ */
#define BOARD_CHARG_PORT            GPIOA
#define BOARD_CHARG_PIN             GPIO_Pin_7

/* ═══════════════════════════════════════════════════
 *  WS2812 LED 灯串
 *  PA8 TIM1_CH1 复用推挽（数据）
 *  PA6 推挽输出（电源控制）
 * ═══════════════════════════════════════════════════ */
#define BOARD_WS2812_DATA_PORT      GPIOA
#define BOARD_WS2812_DATA_PIN       GPIO_Pin_8
#define BOARD_WS2812_POWER_PORT     GPIOA
#define BOARD_WS2812_POWER_PIN      GPIO_Pin_6

/* ═══════════════════════════════════════════════════
 *  调试串口
 *  PA9 USART1_TX 复用推挽
 * ═══════════════════════════════════════════════════ */
#define BOARD_DEBUG_UART            USART1
#define BOARD_DEBUG_UART_TX_PORT    GPIOA
#define BOARD_DEBUG_UART_TX_PIN     GPIO_Pin_9

#ifdef __cplusplus
}
#endif
#endif /* BSP_PINMAP_H */
