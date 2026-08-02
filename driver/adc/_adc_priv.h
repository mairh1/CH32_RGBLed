/**
 * @file    _adc_priv.h
 * @brief   ADC 驱动私有定义（仅供 driver/adc/ 内部使用）
 * @note    包含 DMA 通道配置、内部超时等不对外暴露的定义
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef ADC_PRIV_H
#define ADC_PRIV_H

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════════════════════════════════════════════════
 *  DMA 忙等待超时（循环次数）
 * ═══════════════════════════════════════════════════ */
#define ADC_DMA_TIMEOUT_LOOPS           10000U
#define ADC_CALIBRATION_TIMEOUT_LOOPS   100000U

/* ═══════════════════════════════════════════════════
 *  ADC DMA 中断通道配置（内部使用）
 * ═══════════════════════════════════════════════════ */
#define ADC_DMA_IRQ_CHANNEL         DMA1_Channel1_IRQn
#define ADC_DMA_IT_TC_FLAG          DMA1_IT_TC1
#define ADC_DMA_FLAG_TC             DMA1_FLAG_TC1

#ifdef __cplusplus
}
#endif
#endif /* ADC_PRIV_H */
