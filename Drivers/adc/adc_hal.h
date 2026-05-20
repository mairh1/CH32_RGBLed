/**
 * @file    adc_hal.h
 * @brief   ADC硬件抽象层（HAL）头文件
 * @details 基于 CH32L103 的 ADC1 模块底层驱动，包含寄存器级配置、
 *          类型定义、全局变量声明及底层硬件操作接口。
 *          本文件不包含任何业务逻辑（如校准、电压转换、均值计算等）。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 * @copyright Copyright (c) 2026
 */

#ifndef ADC_HAL_H
#define ADC_HAL_H

#include "ch32l103.h"
#include "debug.h"

/*============================================================================*/
/*                              宏定义配置区域                                  */
/*============================================================================*/

/**
 * @defgroup ADC_HAL_Config  ADC HAL配置宏定义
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
#define ADC_SHUTDOWN_VOLTAGE        3300

/** @brief 采样补偿值（单位：mV） */
#define ADC_SAMPLING_COMPENSATION   0

/** @} */

/**
 * @defgroup ADC_HAL_GPIO_EN_Config  GPIO EN配置宏定义
 * @brief    ADC对应GPIO EN引脚配置
 * @{
 */

/** @brief ADC EN GPIO端口 */
#define ADC_EN_GPIO_PORT               GPIOA

/** @brief ADC EN GPIO时钟 */
#define ADC_EN_GPIO_RCC                RCC_PB2Periph_GPIOA

/** @brief ADC EN GPIO引脚 */
#define ADC_EN_GPIO_PIN                GPIO_Pin_10

/** @} */

/**
 * @defgroup ADC_HAL_GPIO_Config  GPIO配置宏定义
 * @brief    ADC对应GPIO模拟输入引脚配置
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
/*                          HAL函数声明区域                                    */
/*============================================================================*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  ADC EN引脚初始化
 * @param  无
 * @retval 无
 * @note   配置EN引脚为推挽输出，初始输出低电平并延时稳定
 */
void ADC_Init_EnablePin(void);

/**
 * @brief  设置ADC使能引脚输出状态
 * @param  state: ENABLE-使能ADC功能 DISABLE-关闭ADC功能
 * @retval 无
 * @note   切换状态后自动延时20ms等待稳定
 */
void ADC_Set_EnablePin(FunctionalState state);

/**
 * @brief  ADC基础功能初始化
 * @param  无
 * @retval 无
 * @note   配置GPIO模拟输入、ADC独立模式/连续转换/软件触发/DMA、校准
 * @warning 调用前需确保系统时钟已配置完成
 */
void ADC_Init_Base(void);

/**
 * @brief  ADC DMA初始化
 * @param  mem_address: 内存目标地址（32位对齐）
 * @retval 无
 * @note   配置DMA为外设到内存、半字传输、正常模式，使能传输完成中断
 */
void ADC_Init_DMA(uint32_t mem_address);

/**
 * @brief  ADC外设初始化
 * @param  无
 * @retval 无
 * @note   完整的ADC初始化流程：EN引脚 → 基础配置 → DMA → 校准
 *         初始化完成后自动启动一次DMA转换，确保硬件就绪
 * @warning 初始化前需确保系统时钟已配置完成
 */
void ADC_Init_Peripheral(void);

/**
 * @brief  获取指定通道的ADC采样值（单次阻塞模式）
 * @param  channel: ADC通道号，范围 ADC_Channel_0 ~ ADC_Channel_17
 * @retval 12位ADC转换结果（0-4095），超时返回0
 * @note   使用阻塞方式等待转换完成，适用于低频采样
 * @code
 *         uint16_t value = ADC_Get_ChannelValue(ADC_Channel_1);
 * @endcode
 */
uint16_t ADC_Get_ChannelValue(uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* ADC_HAL_H */
