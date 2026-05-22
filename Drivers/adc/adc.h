/**
 * @file    adc.h
 * @brief   ADC 业务层头文件
 * @details 基于 ADC HAL 层的上层业务接口，提供：
 *          - DMA 传输管理（启动/停止/状态查询）
 *          - 数据校准与电压转换
 *          - 缓冲区统计分析（均值、去极值均值）
 *          - 应用级 ADC 采样封装
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#ifndef ADC_H
#define ADC_H

#include "adc_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  启动 ADC DMA 转换
 * @note   仅在 DMA 空闲时启动新的转换，避免数据冲突
 */
void adc_start_dma(void);

/**
 * @brief  停止 ADC 转换
 * @note   禁用 ADC 软件转换和 DMA 通道，清除传输完成标志
 */
void adc_stop_dma(void);

/**
 * @brief  应用校准值到原始 ADC 数据
 * @param  raw_value  原始 ADC 采样值
 * @retval 校准后的 ADC 值，范围限制在 0 ~ ADC_MAX_DIGITAL_VALUE
 */
uint16_t adc_apply_calibration(int16_t raw_value);

/**
 * @brief  获取 ADC 通道1 的电压值（DMA 模式，完整流程）
 * @retval 电压值（单位：mV），超时返回 0
 */
uint16_t adc_get_voltage(void);

/**
 * @brief  将 ADC 数字值转换为电压值（mV）
 * @param  adc_value  ADC 数字值（0 ~ ADC_MAX_DIGITAL_VALUE）
 * @param  vref_mv    参考电压（单位：mV）
 * @retval 电压值（单位：mV）
 */
uint16_t adc_convert_to_millivolt(uint16_t adc_value, uint16_t vref_mv);

/**
 * @brief  获取 DMA 缓冲区的平均值（含校准）
 * @retval 缓冲区数据的平均值，数据未就绪返回 0
 */
uint16_t adc_get_average(void);

/**
 * @brief  获取 DMA 缓冲区的平均值（去极值，含校准）
 * @retval 去极值后的缓冲区平均值 × 2，数据未就绪返回 0
 */
uint16_t adc_get_trimmed_average(void);

/**
 * @brief  检查 DMA 传输是否完成
 * @retval 1: 传输完成，0: 传输进行中
 */
static inline uint8_t adc_is_dma_complete(void) {
    return g_adc_dma_transfer_complete;
}

/**
 * @brief  清除 DMA 传输完成标志
 */
static inline void adc_clear_dma_flag(void) {
    g_adc_dma_transfer_complete = 0;
}

#ifdef __cplusplus
}
#endif

#endif /* ADC_H */
