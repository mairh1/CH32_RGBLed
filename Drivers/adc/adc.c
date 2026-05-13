/**
 * @file    adc.c
 * @brief   ADC业务层实现
 * @details 实现基于 ADC HAL 层的上层业务逻辑，包括：
 *          - DMA传输管理（启动/停止/状态查询）
 *          - 数据校准（带边界保护）
 *          - ADC数字值 → 电压值转换
 *          - 缓冲区统计分析（均值、去极值均值）
 *          - 应用级ADC采样封装（含EN引脚控制、超时保护）
 *          本文件不包含底层寄存器操作，所有硬件访问通过 adc_hal.h 完成。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 * @copyright Copyright (c) 2026
 */

#include "adc.h"
#include <stdio.h>

/*============================================================================*/
/*                          业务函数实现                                        */
/*============================================================================*/

/**
 * @brief  启动ADC DMA转换
 * @details 检查DMA空闲状态后执行完整的DMA传输启动流程：
 *          1. 若DMA正在传输（标志未置位且计数器>0），直接返回
 *          2. 重新初始化DMA通道
 *          3. 使能DMA并配置采样通道
 *          4. 启动软件转换
 * @note   内部调用 HAL 层 ADC_Init_DMA 重置DMA计数器
 */
void ADC_Start_DMA(void)
{
    if (g_adc_dma_transfer_complete == 0 &&
        DMA_GetCurrDataCounter(ADC_DMA_CHANNEL) > 0) {
        return;
    }

    ADC_Init_DMA((uint32_t)g_adc_buffer);

    DMA_Cmd(ADC_DMA_CHANNEL, ENABLE);

    ADC_RegularChannelConfig(ADC_INSTANCE, ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);
}

/**
 * @brief  停止ADC转换
 * @details 依次禁用ADC软件转换和DMA通道，清除传输完成标志
 */
void ADC_Stop_DMA(void)
{
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);

    DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);

    g_adc_dma_transfer_complete = 0;
}

/**
 * @brief  应用校准值到原始ADC数据
 * @param  raw_value: 原始ADC采样值（可为负值以支持负校准）
 * @retval 校准后的ADC值，自动钳位到 [0, ADC_MAX_DIGITAL_VALUE] 范围
 * @note   使用 int32_t 中间变量防止溢出
 */
uint16_t ADC_Apply_Calibration(int16_t raw_value)
{
    int32_t calibrated = (int32_t)raw_value + g_adc_calibration_value;

    if (calibrated < 0)
        return 0;

    if (calibrated > ADC_MAX_DIGITAL_VALUE)
        return ADC_MAX_DIGITAL_VALUE;

    return (uint16_t)calibrated;
}

/**
 * @brief  获取ADC通道1的电压值（DMA模式，完整流程）
 * @details 应用级ADC采样封装，完整流程：
 *          1. 使能EN引脚（开启外部电路供电）
 *          2. 启动DMA转换
 *          3. 阻塞等待DMA传输完成（带超时保护）
 *          4. 对缓冲区数据去极值并取均值
 *          5. 转换为电压值（mV）
 *          6. 扣除采样补偿值
 *          7. 清除传输完成标志
 * @retval 电压值（单位：mV），超时返回0并打印错误信息
 * @warning 包含阻塞等待，超时时间约10000个循环周期
 */
uint16_t ADC_Get_Voltage(void)
{
    ADC_Set_EnablePin(ENABLE);

    ADC_Start_DMA();

    uint32_t timeout = 10000;

    while (ADC_Is_DMA_Complete() != 1)
    {
        if (--timeout == 0)
        {
            printf("timeout!!!!!");
            return 0;
        }
    }

    uint16_t voltage_mv = ADC_Convert_ToMillivolt(ADC_Get_TrimmedAverage(), ADC_VREF_MV);

    voltage_mv -= ADC_SAMPLING_COMPENSATION;

    g_adc_dma_transfer_complete = 0;

    return voltage_mv;
}

/**
 * @brief  将ADC数字值转换为电压值（mV）
 * @param  adc_value: ADC数字值（0 ~ ADC_MAX_DIGITAL_VALUE）
 * @param  vref_mv: 参考电压（单位：mV）
 * @retval 电压值（单位：mV）
 * @note   使用 uint32_t 中间变量防止乘法溢出
 */
uint16_t ADC_Convert_ToMillivolt(uint16_t adc_value, uint16_t vref_mv)
{
    uint32_t temp = (uint32_t)adc_value * vref_mv;
    return (uint16_t)(temp / ADC_MAX_DIGITAL_VALUE);
}

/**
 * @brief  获取DMA缓冲区的平均值（含校准）
 * @details 遍历缓冲区所有采样值，逐一应用校准后累加取平均
 * @retval 校准后的缓冲区平均值，数据未就绪返回0
 */
uint16_t ADC_Get_Average(void)
{
    if (g_adc_dma_transfer_complete == 0)
        return 0;

    uint32_t sum = 0;
    for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++) {
        sum += ADC_Apply_Calibration((int16_t)g_adc_buffer[i]);
    }

    return (uint16_t)(sum / ADC_BUFFER_SIZE);
}

/**
 * @brief  获取DMA缓冲区的平均值（去极值，含校准）
 * @details 通过单次遍历查找最大值和最小值后去除，避免排序，
 *          对剩余 (ADC_BUFFER_SIZE - 2) 个值应用校准并取平均，
 *          最终结果乘以2
 * @retval 去极值校准后的平均值 × 2，数据未就绪返回0
 * @note   算法复杂度从 O(n?) 优化为 O(n)，无需复制缓冲区
 */
uint16_t ADC_Get_TrimmedAverage(void)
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
        sum += ADC_Apply_Calibration((int16_t)g_adc_buffer[i]);
    }

    return (uint16_t)((sum / (ADC_BUFFER_SIZE - 2)) * 2);
}
