/**
 * @file    config_clock.h
 * @version v1.0.0
 * @date    2026-06-23
 * @brief   时钟频率相关宏
 * @note    实际时钟树配置在 User/system_ch32l103.c 中完成，本文件仅提供
 *          频率常量供各驱动计算分频/预分频使用。
 * @author  Maiooo
 */

#ifndef CONFIG_CLOCK_H
#define CONFIG_CLOCK_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ═══════════════════════════════════════════════════
 *  系统时钟
 *  system_ch32l103.c 中启用 SYSCLK_FREQ_96MHz_HSI
 * ═══════════════════════════════════════════════════ */
#define SYSCLK_FREQ_HZ      96000000UL   /**< 系统主频 96MHz（HSI/2 × 12） */
#define HCLK_FREQ_HZ        96000000UL   /**< AHB = SYSCLK */
#define PCLK2_FREQ_HZ       96000000UL   /**< APB2 = HCLK */
#define PCLK1_FREQ_HZ       48000000UL   /**< APB1 = HCLK/2 */

/* ═══════════════════════════════════════════════════
 *  系统 10ms 心跳（TIM2）
 *  96MHz / 9600 / 100 = 100Hz = 10ms
 * ═══════════════════════════════════════════════════ */
#define SYSTEM_TICK_HZ          100UL                       /**< 心跳频率 100Hz */
#define SYSTEM_TICK_MS          (1000UL / SYSTEM_TICK_HZ)   /**< 每心跳 10ms */
#define SYSTEM_TICK_PERIOD      100U                        /**< TIM2 自动重装载值 */
#define SYSTEM_TICK_PRESCALER   9600U                       /**< TIM2 预分频值 */

/* ═══════════════════════════════════════════════════
 *  调试串口
 * ═══════════════════════════════════════════════════ */
#define DEBUG_UART_BAUDRATE 115200UL   /**< 调试 USART 波特率 */

#ifdef __cplusplus
}
#endif
#endif /* CONFIG_CLOCK_H */
