/**
 * @file    adc.h
 * @brief   ADC驱动程序头文件
 * @details 基于 CH32L103 的 ADC1 模块驱动，支持 DMA 传输和单次转换模式
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-03-09
 * @copyright Copyright (c) 2026
 */

#ifndef ADC_H
#define ADC_H

#include "main.h"

/*============================================================================*/
/*                              宏定义配置区域                                  */
/*============================================================================*/

/**
 * @defgroup ADC_Config  ADC配置宏定义
 * @brief    ADC硬件配置参数
 * @{
 */

/** @brief ADC采样缓冲区大小 */
#define ADC_BUFFER_SIZE             10U

/** @brief ADC外设实例 */
#define ADC_INSTANCE                ADC1

/** @brief ADC采样通道 */
#define ADC_CHANNEL                 ADC_Channel_1

/** @brief ADC DMA时钟使能 */
#define ADC_DMA_RCC                 RCC_HBPeriph_DMA1

/** @brief ADC DMA通道 */
#define ADC_DMA_CHANNEL             DMA1_Channel1

/** @brief ADC DMA中断通道 */
#define ADC_DMA_IRQ_CHANNEL         DMA1_Channel1_IRQn

/** @brief ADC数据寄存器地址（用于DMA） */
#define ADC_DMA_PERIPH_ADDR         ((uint32_t)&ADC1->RDATAR)

/** @brief ADC参考电压（单位：mV），默认3.3V */
#define ADC_VREF_MV                 3300U

/** @brief ADC最大数字值（12位分辨率） */
#define ADC_MAX_DIGITAL_VALUE       4095U

/** @brief 关机电压（单位：mV） */
#define ADC_SHUTDOWN_VOLTAGE        1000

/** @brief 采样补偿值（单位：mV） */
#define ADC_SAMPLING_COMPENSATION   0

/** @} */

/**
 * @defgroup GPIO_Config  GPIO配置宏定义
 * @brief    ADC对应GPIO EN引脚配置
 * @{
 */
 
/** @brief ADC EN GPIO端口 */
#define ADC_EN_GPIO_PORT               GPIOA

/** @brief ADC EN GPIO时钟 */
#define ADC_EN_GPIO_RCC                RCC_PB2Periph_GPIOA

/** @brief ADC EN GPIO引脚 */
#define ADC_EN_GPIO_PIN                GPIO_Pin_10

/**
 * @defgroup GPIO_Config  GPIO配置宏定义
 * @brief    ADC对应GPIO引脚配置
 * @{
 */

/** @brief ADC GPIO端口 */
#define ADC_GPIO_PORT               GPIOA

/** @brief ADC GPIO时钟 */
#define ADC_GPIO_RCC                RCC_PB2Periph_GPIOA

/** @brief ADC GPIO引脚 */
#define ADC_GPIO_PIN                GPIO_Pin_1

/** @} */

/*============================================================================*/
/*                              类型定义区域                                    */
/*============================================================================*/

/**
 * @brief  ADC操作状态枚举
 */
typedef enum {
    ADC_STATUS_OK = 0,      /**< 操作成功 */
    ADC_STATUS_ERROR,       /**< 操作失败 */
    ADC_STATUS_BUSY,        /**< ADC忙 */
    ADC_STATUS_TIMEOUT      /**< 操作超时 */
} ADC_StatusTypeDef;

/**
 * @brief  ADC工作模式枚举
 */
typedef enum {
    ADC_MODE_SINGLE = 0,    /**< 单次转换模式 */
    ADC_MODE_CONTINUOUS     /**< 连续转换模式 */
} ADC_ModeTypeDef;

/*============================================================================*/
/*                          全局变量声明区域                                    */
/*============================================================================*/

/** @brief ADC DMA传输完成标志 */
extern volatile uint8_t g_adc_dma_transfer_complete;

/** @brief ADC采样数据缓冲区 */
extern uint16_t g_adc_buffer[ADC_BUFFER_SIZE];

/** @brief ADC校准值 */
extern int16_t g_adc_calibration_value;

/*============================================================================*/
/*                          函数声明区域                                        */
/*============================================================================*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  ADC EN引脚初始化（私有函数）
 * @param  无
 * @retval 无
 */
void ADC_Status_Init(void);

/**
 * @brief  设置ADC使能引脚输出状态
 * @param  state: ENABLE-使能ADC功能 DISABLE-关闭ADC功能
 * @retval 无
 */
void ADC_Set_Out_Status(FunctionalState state);

/**
 * @brief  ADC基础功能初始化（私有函数）
 * @param  无
 * @retval 无
 */
void ADC_Base_Init(void);

/**
 * @brief  ADC DMA初始化（私有函数）
 * @param  mem_address: 内存目标地址
 * @retval 无
 */
void ADC_DMA_Init(uint32_t mem_address);

/**
 * @brief  ADC外设初始化
 * @param  无
 * @retval 无
 * @note   配置ADC1为独立模式、连续转换、软件触发，并启用DMA传输
 * @warning 初始化前需确保系统时钟已配置完成
 */
void ADC_Peripheral_Init(void);

/**
 * @brief  启动ADC DMA转换
 * @param  无
 * @retval 无
 * @note   仅在DMA空闲时启动新的转换，避免数据冲突
 * @see    ADC_Peripheral_Init
 */
void ADC_Start_DMA_Conversion(void);

/**
 * @brief  停止ADC转换
 * @param  无
 * @retval 无
 * @note   禁用ADC和DMA，清除转换标志
 */
void ADC_Stop_Conversion(void);

/**
 * @brief  获取指定通道的ADC采样值（单次模式）
 * @param  channel: ADC通道号，范围 ADC_Channel_0 ~ ADC_Channel_17
 * @retval 12位ADC转换结果（0-4095）
 * @note   此函数使用阻塞方式等待转换完成，适用于低频采样
 * @code
 *         uint16_t value = ADC_Get_Channel_Value(ADC_Channel_1);
 * @endcode
 */
uint16_t ADC_Get_Channel_Value(uint8_t channel);

/**
 * @brief 获取 ADC通道1 的ADC采样值（DMA模式）
 * @retval 12位ADC转换结果（0-4095）
 */
uint16_t ADC_DMA_Get_Value(void);

/**
 * @brief  应用校准值到原始ADC数据
 * @param  raw_value: 原始ADC采样值
 * @retval 校准后的ADC值，范围限制在 0-4095
 * @note   校准公式：result = raw_value + calibration_value
 *         自动进行边界保护，防止溢出
 */
uint16_t ADC_Apply_Calibration(int16_t raw_value);

/**
 * @brief  将ADC数字值转换为电压值（mV）
 * @param  adc_value: ADC数字值（0-4095）
 * @param  vref_mv: 参考电压（单位：mV），常用值3300表示3.3V
 * @retval 电压值（单位：mV）
 * @note   计算公式：Vout = (adc_value * vref_mv) / 4095
 *         使用32位中间变量防止乘法溢出
 * @code
 *         uint16_t voltage = ADC_To_Millivolt(adc_val, 3300);
 * @endcode
 */
uint16_t ADC_To_Millivolt(uint16_t adc_value, uint16_t vref_mv);

/**
 * @brief  获取DMA缓冲区的平均值
 * @param  无
 * @retval 缓冲区数据的平均值
 * @note   自动跳过未完成的DMA传输
 * @pre    需确保DMA传输已完成（g_adc_dma_transfer_complete == 1）
 */
uint16_t ADC_Get_Buffer_Average(void);

/**
 * @brief  获取DMA缓冲区的平均值(去极值)
 * @param  无
 * @retval 缓冲区数据的平均值
 * @note   自动跳过未完成的DMA传输
 * @pre    需确保DMA传输已完成（g_adc_dma_transfer_complete == 1）
 */
uint16_t ADC_Get_Buffer_Average_Trimming(void);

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