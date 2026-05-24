/**
 * @file    adc_hal.h
 * @brief   ADC 硬件抽象层（HAL）头文件
 * @details 基于 CH32L103 的 ADC1 模块底层驱动，包含寄存器级配置、
 *          类型定义、全局变量声明及底层硬件操作接口。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#ifndef ADC_HAL_H
#define ADC_HAL_H

#include "ch32l103.h"
#include "debug.h"

/**
 * @defgroup ADC_HAL_Config  ADC HAL 配置宏定义
 * @{
 */

/** @brief ADC 采样缓冲区大小 */
#define ADC_BUFFER_SIZE             10U

/** @brief ADC 外设实例 */
#define ADC_INSTANCE                ADC1

/** @brief ADC 采样通道 */
#define ADC_CHANNEL                 ADC_Channel_1

/** @brief ADC DMA 时钟使能 */
#define ADC_DMA_RCC                 RCC_HBPeriph_DMA1

/** @brief ADC DMA 通道 */
#define ADC_DMA_CHANNEL             DMA1_Channel1

/** @brief ADC DMA 中断通道 */
#define ADC_DMA_IRQ_CHANNEL         DMA1_Channel1_IRQn

/** @brief ADC 数据寄存器地址（用于 DMA） */
#define ADC_DMA_PERIPH_ADDR         ((uint32_t)&ADC1->RDATAR)

/** @brief ADC 参考电压（单位：mV），默认 3.3V */
#define ADC_VREF_MV                 3300U

/** @brief ADC 最大数字值（12位分辨率） */
#define ADC_MAX_DIGITAL_VALUE       4095U

/** @brief 关机电压（单位：mV） */
#define ADC_SHUTDOWN_VOLTAGE        3300

/** @brief 采样补偿值（单位：mV） */
#define ADC_SAMPLING_COMPENSATION   0

/** @brief 内部 VREFINT 标称电压（mV），CH32L103 典型值 1200mV */
#define ADC_VREFINT_MV               1200U

/** @brief 内部参考电压 ADC 通道 */
#define ADC_VREFINT_CHANNEL          ADC_Channel_17

/** @} */

/**
 * @defgroup ADC_HAL_GPIO_EN_Config  GPIO EN 配置宏定义
 * @{
 */

/** @brief ADC EN GPIO 端口 */
#define ADC_EN_GPIO_PORT               GPIOA

/** @brief ADC EN GPIO 时钟 */
#define ADC_EN_GPIO_RCC                RCC_PB2Periph_GPIOA

/** @brief ADC EN GPIO 引脚 */
#define ADC_EN_GPIO_PIN                GPIO_Pin_10

/** @} */

/**
 * @defgroup ADC_HAL_GPIO_Config  GPIO 配置宏定义
 * @{
 */

/** @brief ADC GPIO 端口 */
#define ADC_GPIO_PORT               GPIOA

/** @brief ADC GPIO 时钟 */
#define ADC_GPIO_RCC                RCC_PB2Periph_GPIOA

/** @brief ADC GPIO 引脚 */
#define ADC_GPIO_PIN                GPIO_Pin_1

/** @} */

/**
 * @brief ADC 操作状态枚举
 */
typedef enum {
    ADC_STATUS_OK = 0,      /**< 操作成功 */
    ADC_STATUS_ERROR,       /**< 操作失败 */
    ADC_STATUS_BUSY,        /**< ADC 忙 */
    ADC_STATUS_TIMEOUT      /**< 操作超时 */
} adc_status_t;

/**
 * @brief ADC 工作模式枚举
 */
typedef enum {
    ADC_MODE_SINGLE = 0,    /**< 单次转换模式 */
    ADC_MODE_CONTINUOUS     /**< 连续转换模式 */
} adc_mode_t;

/** @brief ADC DMA 传输完成标志 */
extern volatile uint8_t g_adc_dma_transfer_complete;

/** @brief ADC 采样数据缓冲区 */
extern uint16_t g_adc_buffer[ADC_BUFFER_SIZE];

/** @brief ADC 校准值 */
extern int16_t g_adc_calibration_value;

/**
 * @brief  ADC EN 引脚初始化
 * @details 配置 EN 引脚为推挽输出，初始输出低电平并延时稳定
 */
void adc_init_enable_pin(void);

/**
 * @brief  设置 ADC 使能引脚输出状态
 * @param  state  ENABLE-使能ADC功能 DISABLE-关闭ADC功能
 */
void adc_set_enable_pin(FunctionalState state);

/**
 * @brief  ADC 基础功能初始化
 * @details 配置 GPIO 模拟输入、ADC 独立模式/连续转换/软件触发/DMA、校准
 */
void adc_init_base(void);

/**
 * @brief  ADC DMA 初始化
 * @param  mem_address  内存目标地址（32位对齐）
 */
void adc_init_dma(uint32_t mem_address);

/**
 * @brief  ADC 外设初始化
 * @details 完整的 ADC 初始化流程：EN 引脚 → 基础配置 → DMA → 校准
 */
void adc_init_peripheral(void);

/**
 * @brief  获取指定通道的 ADC 采样值（单次阻塞模式）
 * @param  channel  ADC 通道号
 * @retval 12位 ADC 转换结果（0-4095），超时返回0
 */
uint16_t adc_get_channel_value(uint8_t channel);

#endif /* ADC_HAL_H */
