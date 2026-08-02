/**
 * @file    _ws2812_priv.h
 * @brief   WS2812 驱动私有头文件
 * @details 仅在本驱动子目录内（ws2812.c / ws2812_effects.c / ws2812_effects_config.c）
 *          使用，不对外暴露。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef WS2812_PRIV_H
#define WS2812_PRIV_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ═══════════════════════════════════════════════════
 *  GPIO 引脚宏（HAL 层使用）
 * ═══════════════════════════════════════════════════ */
#define WS2812_DATA_PIN        GPIO_Pin_8          /**< 数据引脚 PA8 (TIM1_CH1) */
#define WS2812_DATA_PORT       GPIOA               /**< 数据端口 */
#define WS2812_TIM             TIM1                /**< 使用的定时器 */
#define WS2812_POWER_PIN       GPIO_Pin_6          /**< 电源控制引脚 PA6 */
#define WS2812_POWER_PORT      GPIOA               /**< 电源控制端口 */

/* ═══════════════════════════════════════════════════
 *  缓冲区参数（与 ws2812.h 保持一致）
 * ═══════════════════════════════════════════════════ */
#ifndef WS2812_NUM_LEDS
#define WS2812_NUM_LEDS        8
#endif
#define WS2812_BITS_PER_LED    24
#define WS2812_RESET_CYCLES    60
#define WS2812_BUF_SIZE        ((WS2812_NUM_LEDS * WS2812_BITS_PER_LED) + WS2812_RESET_CYCLES)

/* ═══════════════════════════════════════════════════
 *  DMA 中断通道（内部使用）
 * ═══════════════════════════════════════════════════ */
#define WS2812_DMA_CHANNEL      DMA1_Channel5       /**< WS2812 DMA 通道 */
#define WS2812_DMA_IRQn         DMA1_Channel5_IRQn   /**< WS2812 DMA 中断向量 */
#define WS2812_DMA_IT_TC        DMA1_IT_TC5          /**< DMA 传输完成中断标志 */

/** @brief 等待上一帧 DMA 完成的最大轮询次数 */
#define WS2812_DMA_TIMEOUT_LOOPS 1000000U

#ifdef __cplusplus
}
#endif
#endif /* WS2812_PRIV_H */
