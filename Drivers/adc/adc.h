/**
 * @file    adc.h
 * @brief   ADC业务层头文件
 * @details 基于 ADC HAL 层的上层业务接口，提供：
 *          - DMA传输管理（启动/停止/状态查询）
 *          - 数据校准与电压转换
 *          - 缓冲区统计分析（均值、去极值均值）
 *          - 应用级ADC采样封装
 *          本文件不包含底层寄存器操作，所有硬件访问通过 adc_hal.h 完成。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 * @copyright Copyright (c) 2026
 */

#ifndef ADC_H
#define ADC_H

#include "adc_hal.h"

/*============================================================================*/
/*                          业务函数声明区域                                    */
/*============================================================================*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  启动ADC DMA转换
 * @param  无
 * @retval 无
 * @note   仅在DMA空闲时启动新的转换，避免数据冲突；
 *         内部自动重新初始化DMA并配置采样通道
 * @see    ADC_Stop_DMA
 */
void ADC_Start_DMA(void);

/**
 * @brief  停止ADC转换
 * @param  无
 * @retval 无
 * @note   禁用ADC软件转换和DMA通道，清除传输完成标志
 * @see    ADC_Start_DMA
 */
void ADC_Stop_DMA(void);

/**
 * @brief  应用校准值到原始ADC数据
 * @param  raw_value: 原始ADC采样值
 * @retval 校准后的ADC值，范围限制在 0 ~ ADC_MAX_DIGITAL_VALUE
 * @note   校准公式：result = raw_value + g_adc_calibration_value
 *         自动进行边界保护，防止溢出
 */
uint16_t ADC_Apply_Calibration(int16_t raw_value);

/**
 * @brief  获取ADC通道1的电压值（DMA模式，完整流程）
 * @param  无
 * @retval 电压值（单位：mV），超时返回0
 * @note   完整流程：使能EN引脚 → 启动DMA转换 → 等待完成 →
 *         去极值均值 → 电压转换 → 补偿修正
 * @warning 包含阻塞等待，调用频率受DMA转换时间限制
 */
uint16_t ADC_Get_Voltage(void);

/**
 * @brief  将ADC数字值转换为电压值（mV）
 * @param  adc_value: ADC数字值（0 ~ ADC_MAX_DIGITAL_VALUE）
 * @param  vref_mv: 参考电压（单位：mV），常用值 ADC_VREF_MV 表示3.3V
 * @retval 电压值（单位：mV）
 * @note   计算公式：Vout = (adc_value * vref_mv) / ADC_MAX_DIGITAL_VALUE
 *         使用32位中间变量防止乘法溢出
 * @code
 *         uint16_t voltage = ADC_Convert_ToMillivolt(adc_val, ADC_VREF_MV);
 * @endcode
 */
uint16_t ADC_Convert_ToMillivolt(uint16_t adc_value, uint16_t vref_mv);

/**
 * @brief  获取DMA缓冲区的平均值（含校准）
 * @param  无
 * @retval 缓冲区数据的平均值，数据未就绪返回0
 * @note   自动跳过未完成的DMA传输，对每个采样值应用校准
 * @pre    需确保DMA传输已完成（g_adc_dma_transfer_complete == 1）
 */
uint16_t ADC_Get_Average(void);

/**
 * @brief  获取DMA缓冲区的平均值（去极值，含校准）
 * @param  无
 * @retval 去极值后的缓冲区平均值 × 2，数据未就绪返回0
 * @note   排序后去掉最小值和最大值，对剩余值应用校准后取平均，
 *         最终结果乘以2以补偿分压电阻
 * @pre    需确保DMA传输已完成（g_adc_dma_transfer_complete == 1）
 */
uint16_t ADC_Get_TrimmedAverage(void);

/*============================================================================*/
/*                          内联工具函数                                       */
/*============================================================================*/

/**
 * @brief  检查DMA传输是否完成
 * @param  无
 * @retval 1: 传输完成，0: 传输进行中
 */
static inline uint8_t ADC_Is_DMA_Complete(void) {
    return g_adc_dma_transfer_complete;
}

/**
 * @brief  清除DMA传输完成标志
 * @param  无
 * @retval 无
 */
static inline void ADC_Clear_DMA_Flag(void) {
    g_adc_dma_transfer_complete = 0;
}

#ifdef __cplusplus
}
#endif

#endif /* ADC_H */
