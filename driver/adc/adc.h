/**
 * @file    adc.h
 * @brief   ADC 驱动头文件
 * @details 基于 CH32L103 的 ADC1 模块完整驱动接口，包含：
 *          - 硬件抽象层初始化（GPIO、ADC、DMA、中断）
 *          - DMA 传输管理（启动/停止/状态查询）
 *          - 数据校准与电压转换
 *          - 缓冲区去极值均值
 *          - 单通道阻塞式采样
 * @note    依赖：ch32l103.h, debug.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef ADC_H
#define ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"
#include "debug.h"

/* ═══════════════════════════════════════════════════
 *  ADC 配置宏
 * ═══════════════════════════════════════════════════ */
#define ADC_BUFFER_SIZE             10U                 /**< 采样缓冲区大小 */
#define ADC_INSTANCE                ADC1                 /**< ADC 外设实例 */
#define ADC_CHANNEL                 ADC_Channel_1        /**< 电池采样通道（PA1） */
#define ADC_DMA_RCC                 RCC_HBPeriph_DMA1    /**< ADC DMA 时钟使能 */
#define ADC_DMA_CHANNEL             DMA1_Channel1        /**< ADC DMA 通道 */
#define ADC_DMA_PERIPH_ADDR         ((uint32_t)&ADC1->RDATAR)  /**< ADC 数据寄存器地址 */

#define ADC_MAX_DIGITAL_VALUE       4095U                /**< 12 位分辨率最大值 */

#define ADC_VREF_MV                 3000U                /**< VDD 供电电压（mV），用作 ADC 参考电压 */
#define ADC_SAMPLING_COMPENSATION   0U                   /**< 采样补偿值（mV） */

/** @brief ADC 初始化状态 */
typedef enum {
    ADC_STATUS_OK = 0,
    ADC_STATUS_CALIBRATION_TIMEOUT,
    ADC_STATUS_DMA_TIMEOUT
} adc_status_t;

/* ═══════════════════════════════════════════════════
 *  ADC GPIO 配置宏
 * ═══════════════════════════════════════════════════ */
/** @name 电池电压采样引脚（PA1，模拟输入） */
/** @{ */
#define ADC_GPIO_PORT               GPIOA
#define ADC_GPIO_RCC                RCC_PB2Periph_GPIOA
#define ADC_GPIO_PIN                GPIO_Pin_1
/** @} */

/** @name ADC 前端使能引脚（PA10，推挽输出，高有效） */
/** @{ */
#define ADC_EN_GPIO_PORT            GPIOA
#define ADC_EN_GPIO_RCC             RCC_PB2Periph_GPIOA
#define ADC_EN_GPIO_PIN             GPIO_Pin_10
/** @} */

/* ═══════════════════════════════════════════════════
 *  全局变量声明
 * ═══════════════════════════════════════════════════ */
extern volatile uint8_t g_adc_dma_transfer_complete;   /**< DMA 传输完成标志 */
extern uint16_t g_adc_buffer[ADC_BUFFER_SIZE];         /**< 采样数据缓冲区 */
extern int16_t g_adc_calibration_value;                /**< ADC 校准值 */

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/* --- 硬件抽象层初始化 --- */

/**
 * @brief  ADC EN 引脚初始化
 * @details 配置 EN 引脚为推挽输出，初始输出低电平并延时稳定
 */
void ADC_InitEnablePin(void);

/**
 * @brief  设置 ADC 使能引脚输出状态
 * @param  state  ENABLE-使能 ADC 前端, DISABLE-关闭 ADC 前端
 */
void ADC_SetEnablePin(FunctionalState state);

/**
 * @brief  ADC 基础功能初始化
 * @details 配置 GPIO 模拟输入、ADC 独立模式/连续转换/软件触发/DMA、校准，
 *          并使用 ADC_VREF_MV 指定的固定参考电压进行换算
 * @retval ADC_STATUS_OK 初始化成功
 * @retval ADC_STATUS_CALIBRATION_TIMEOUT 校准等待超时，ADC 已关闭
 */
adc_status_t ADC_InitBase(void);

/**
 * @brief  ADC DMA 初始化
 * @param  mem_address  内存目标地址（32 位对齐）
 */
void ADC_InitDma(uint32_t mem_address);

/**
 * @brief  ADC 外设完整初始化
 * @details 流程：EN 引脚 → 基础配置 → DMA → 启动首次转换验证
 * @retval ADC_STATUS_OK 初始化成功
 * @retval ADC_STATUS_CALIBRATION_TIMEOUT 校准等待超时，ADC 前端已关闭
 * @retval ADC_STATUS_DMA_TIMEOUT 首次 DMA 传输等待超时，ADC 前端已关闭
 */
adc_status_t ADC_InitPeripheral(void);

/**
 * @brief  获取指定通道的 ADC 采样值（单次阻塞模式）
 * @param  channel  ADC 通道号
 * @retval 12 位 ADC 转换结果（0-4095），超时返回 0
 */
uint16_t ADC_GetChannelValue(uint8_t channel);

/* --- DMA 传输管理 --- */

/**
 * @brief  启动 ADC DMA 转换
 * @note   仅在 DMA 空闲时启动新的转换，避免数据冲突
 */
void ADC_StartDma(void);

/**
 * @brief  停止 ADC 转换
 * @note   禁用 ADC 软件转换和 DMA 通道，清除传输完成标志
 */
void ADC_StopDma(void);

/**
 * @brief  应用校准值到原始 ADC 数据
 * @param  raw_value  原始 ADC 采样值
 * @retval 校准后的 ADC 值，范围限制在 0 ~ ADC_MAX_DIGITAL_VALUE
 */
uint16_t ADC_ApplyCalibration(int16_t raw_value);

/**
 * @brief  获取电池电压值并返回采样状态
 * @details 通过 DMA 采样电池通道获取原始 ADC 值，以 VDD 电压作为固定
 *          参考电压换算为毫伏值。
 * @param  voltage_mv 电压输出地址（单位：mV），不得为 NULL
 * @retval ADC_STATUS_OK 采样成功
 * @retval ADC_STATUS_DMA_TIMEOUT DMA 传输等待超时，ADC 前端已关闭
 */
adc_status_t ADC_GetVoltageChecked(uint16_t *voltage_mv);

/**
 * @brief  获取电池电压值（兼容接口）
 * @details 新代码应使用 ADC_GetVoltageChecked() 区分采样失败与 0 mV。
 * @retval 电压值（单位：mV）；采样失败时返回 0
 */
uint16_t ADC_GetVoltage(void);

/**
 * @brief  将 ADC 数字值转换为电压值（mV）
 * @param  adc_value  ADC 数字值（0 ~ ADC_MAX_DIGITAL_VALUE）
 * @param  vref_mv    参考电压（单位：mV）
 * @retval 电压值（单位：mV）
 */
uint16_t ADC_ConvertToMillivolt(uint16_t adc_value, uint16_t vref_mv);

/**
 * @brief  获取 DMA 缓冲区的去极值均值（含校准）
 * @retval 去极值后的缓冲区平均值 × 2，数据未就绪返回 0
 * @note   结果 × 2 用于还原 PCB 上 2:1 分压的实际电池电压
 */
uint16_t ADC_GetTrimmedAverage(void);

/* --- 内联辅助函数 --- */

/**
 * @brief  检查 DMA 传输是否完成
 * @retval 1: 传输完成, 0: 传输进行中
 */
static inline uint8_t ADC_IsDmaComplete(void)
{
    return g_adc_dma_transfer_complete;
}

/**
 * @brief  清除 DMA 传输完成标志
 */
static inline void ADC_ClearDmaFlag(void)
{
    g_adc_dma_transfer_complete = 0;
}

#ifdef __cplusplus
}
#endif
#endif /* ADC_H */
