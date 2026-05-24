/**
 * @file    adc.c
 * @brief   ADC 业务层实现
 * @details 实现基于 ADC HAL 层的上层业务逻辑，包括：
 *          - DMA 传输管理（启动/停止/状态查询）
 *          - 数据校准（带边界保护）
 *          - ADC 数字值 → 电压值转换
 *          - 缓冲区统计分析（均值、去极值均值）
 *          - 应用级 ADC 采样封装
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#include "adc.h"
#include <stdio.h>

/**
 * @brief  启动 ADC DMA 转换
 * @details 检查 DMA 空闲状态后执行完整的 DMA 传输启动流程
 */
void adc_start_dma(void)
{
    if (g_adc_dma_transfer_complete == 0 &&
        DMA_GetCurrDataCounter(ADC_DMA_CHANNEL) > 0) {
        return;
    }

    adc_init_dma((uint32_t)g_adc_buffer);

    DMA_Cmd(ADC_DMA_CHANNEL, ENABLE);

    ADC_RegularChannelConfig(ADC_INSTANCE, ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);
}

/**
 * @brief  停止 ADC 转换
 * @details 依次禁用 ADC 软件转换和 DMA 通道，清除传输完成标志
 */
void adc_stop_dma(void)
{
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);

    DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);

    g_adc_dma_transfer_complete = 0;
}

/**
 * @brief  应用校准值到原始 ADC 数据
 * @param  raw_value  原始 ADC 采样值
 * @retval 校准后的 ADC 值，自动钳位到 [0, ADC_MAX_DIGITAL_VALUE]
 */
uint16_t adc_apply_calibration(int16_t raw_value)
{
    int32_t calibrated = (int32_t)raw_value + g_adc_calibration_value;

    if (calibrated < 0)
        return 0;

    if (calibrated > ADC_MAX_DIGITAL_VALUE)
        return ADC_MAX_DIGITAL_VALUE;

    return (uint16_t)calibrated;
}

/**
 * @brief  获取 ADC 的电压值（mV），使用内部 VREFINT 校准
 * @details 先通过 DMA 采样电池通道获取原始 ADC 值，再单次采样内部
 *          VREFINT（通道 17）反算真实 VDDA，最终用真实 VDDA 换算电压。
 *          若 VREFINT 采样异常则回退到固定参考电压 ADC_VREF_MV。
 * @retval 电压值（单位：mV），超时返回 0
 */
uint16_t adc_get_voltage(void)
{
    adc_set_enable_pin(ENABLE);

    adc_start_dma();

    uint32_t timeout = 10000;

    while (adc_is_dma_complete() != 1)
    {
        if (--timeout == 0)
        {
            return 0;
        }
    }

    uint16_t battery_raw = adc_get_trimmed_average();

    g_adc_dma_transfer_complete = 0;

    uint16_t vrefint_raw = adc_get_channel_value(ADC_VREFINT_CHANNEL);

    uint16_t vdda_mv;

    if (vrefint_raw > 0)
    {
        vdda_mv = (uint32_t)ADC_VREFINT_MV * ADC_MAX_DIGITAL_VALUE / vrefint_raw;
    }
    else
    {
        vdda_mv = ADC_VREF_MV;
    }

    uint16_t voltage_mv = adc_convert_to_millivolt(battery_raw, vdda_mv);

    voltage_mv -= ADC_SAMPLING_COMPENSATION;

    return voltage_mv;
}

/**
 * @brief  将 ADC 数字值转换为电压值（mV）
 * @param  adc_value  ADC 数字值
 * @param  vref_mv    参考电压（单位：mV）
 * @retval 电压值（单位：mV）
 */
uint16_t adc_convert_to_millivolt(uint16_t adc_value, uint16_t vref_mv)
{
    uint32_t temp = (uint32_t)adc_value * vref_mv;
    return (uint16_t)(temp / ADC_MAX_DIGITAL_VALUE);
}

/**
 * @brief  获取 DMA 缓冲区的平均值（含校准）
 * @retval 校准后的缓冲区平均值，数据未就绪返回 0
 */
uint16_t adc_get_average(void)
{
    if (g_adc_dma_transfer_complete == 0)
        return 0;

    uint32_t sum = 0;
    for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++) {
        sum += adc_apply_calibration((int16_t)g_adc_buffer[i]);
    }

    return (uint16_t)(sum / ADC_BUFFER_SIZE);
}

/**
 * @brief  获取 DMA 缓冲区的平均值（去极值，含校准）
 * @retval 去极值校准后的平均值 × 2，数据未就绪返回 0
 */
uint16_t adc_get_trimmed_average(void)
{
    if (g_adc_dma_transfer_complete == 0)
        return 0;

    uint16_t min_val = UINT16_MAX;
    uint16_t max_val = 0;
    uint8_t min_idx = 0;
    uint8_t max_idx = 0;

    for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++) {
        uint16_t val = g_adc_buffer[i];
        if (val < min_val) { min_val = val; min_idx = i; }
        if (val > max_val) { max_val = val; max_idx = i; }
    }

    uint32_t sum = 0;
    for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++) {
        if (i == min_idx || i == max_idx) continue;
        sum += adc_apply_calibration((int16_t)g_adc_buffer[i]);
    }

    return (uint16_t)((sum / (ADC_BUFFER_SIZE - 2)) * 2);
}
