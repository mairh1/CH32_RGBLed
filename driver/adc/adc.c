/**
 * @file    adc.c
 * @brief   ADC 驱动实现
 * @details 合并 HAL 层与上层 API，基于 CH32L103 ADC1 模块：
 *          - 全局变量定义 + DMA 中断服务程序
 *          - GPIO/ADC/DMA 初始化
 *          - DMA 传输管理与超时保护
 *          - 数据校准、电压转换、去极值均值
 *          - 单通道阻塞式采样
 * @note    依赖：adc.h, _adc_priv.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#include "adc.h"
#include "_adc_priv.h"
#include <stdio.h>

/* ═══════════════════════════════════════════════════
 *  全局变量定义
 * ═══════════════════════════════════════════════════ */

/** @brief ADC DMA 传输完成标志 */
volatile uint8_t g_adc_dma_transfer_complete = 0;

/** @brief ADC 采样数据缓冲区（DMA 目标地址） */
uint16_t g_adc_buffer[ADC_BUFFER_SIZE] = {0};

/** @brief ADC 校准值（工厂校准或运行时校准） */
int16_t g_adc_calibration_value = 0;

extern void Delay_Ms(uint32_t ms);

/**
 * @brief  等待当前 ADC DMA 传输完成
 */
static adc_status_t adc_wait_for_dma_completion(void)
{
    uint32_t timeout = ADC_DMA_TIMEOUT_LOOPS;

    while (ADC_IsDmaComplete() != 1U)
    {
        if (DMA_GetFlagStatus(ADC_DMA_FLAG_TC) != RESET)
        {
            DMA_ClearFlag(ADC_DMA_FLAG_TC);
            DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);
            g_adc_dma_transfer_complete = 1U;
            break;
        }

        if (--timeout == 0U)
        {
            return ADC_STATUS_DMA_TIMEOUT;
        }
    }

    return ADC_STATUS_OK;
}

/* ═══════════════════════════════════════════════════
 *  DMA 中断服务程序
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  DMA1 通道1 中断服务程序（ADC DMA 传输完成中断）
 * @note   此函数为中断处理函数，函数名须与向量表一致
 */
void DMA1_Channel1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void DMA1_Channel1_IRQHandler(void)
{
    if (DMA_GetITStatus(ADC_DMA_IT_TC_FLAG) != RESET)
    {
        DMA_ClearITPendingBit(ADC_DMA_IT_TC_FLAG);

        if (g_adc_dma_transfer_complete != 1)
        {
            g_adc_dma_transfer_complete = 1;

            DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);
        }
    }
}

/* ═══════════════════════════════════════════════════
 *  HAL 层初始化
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  ADC EN 引脚初始化
 * @details 配置 EN 引脚为推挽输出，初始输出低电平并延时 20ms 稳定
 */
void ADC_InitEnablePin(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(ADC_EN_GPIO_RCC, ENABLE);

    gpio_init.GPIO_Pin = ADC_EN_GPIO_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio_init.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(ADC_EN_GPIO_PORT, &gpio_init);

    GPIO_ResetBits(ADC_EN_GPIO_PORT, ADC_EN_GPIO_PIN);

    Delay_Ms(20);
}

/**
 * @brief  设置 ADC 使能引脚输出状态
 * @param  state  ENABLE-使能ADC功能 DISABLE-关闭ADC功能
 */
void ADC_SetEnablePin(FunctionalState state)
{
    if (state == ENABLE) {
        GPIO_SetBits(ADC_EN_GPIO_PORT, ADC_EN_GPIO_PIN);
    } else {
        GPIO_ResetBits(ADC_EN_GPIO_PORT, ADC_EN_GPIO_PIN);
    }
    Delay_Ms(20);
}

/**
 * @brief  ADC 基础功能初始化
 * @details 配置 GPIO 模拟输入、ADC 独立模式/连续转换/软件触发/右对齐/DMA，
 *          启用 FIFO 模式，执行校准流程
 */
adc_status_t ADC_InitBase(void)
{
    ADC_InitTypeDef adc_init = {0};
    GPIO_InitTypeDef gpio_init = {0};
    uint32_t timeout;

    RCC_PB2PeriphClockCmd(ADC_GPIO_RCC, ENABLE);
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    gpio_init.GPIO_Pin = ADC_GPIO_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(ADC_GPIO_PORT, &gpio_init);

    ADC_DeInit(ADC_INSTANCE);

    g_adc_calibration_value = Get_CalibrationValue(ADC_INSTANCE);

    adc_init.ADC_Mode = ADC_Mode_Independent;
    adc_init.ADC_ScanConvMode = DISABLE;
    adc_init.ADC_ContinuousConvMode = ENABLE;
    adc_init.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    adc_init.ADC_DataAlign = ADC_DataAlign_Right;
    adc_init.ADC_NbrOfChannel = 1;
    ADC_Init(ADC_INSTANCE, &adc_init);

    ADC_DMACmd(ADC_INSTANCE, ENABLE);

    ADC_Cmd(ADC_INSTANCE, ENABLE);

    ADC_FIFO_Cmd(ADC_INSTANCE, ENABLE);

    ADC_BufferCmd(ADC_INSTANCE, DISABLE);

    ADC_ResetCalibration(ADC_INSTANCE);
    timeout = ADC_CALIBRATION_TIMEOUT_LOOPS;
    while (ADC_GetResetCalibrationStatus(ADC_INSTANCE))
    {
        if (--timeout == 0U)
        {
            ADC_Cmd(ADC_INSTANCE, DISABLE);
            return ADC_STATUS_CALIBRATION_TIMEOUT;
        }
    }

    ADC_StartCalibration(ADC_INSTANCE);
    timeout = ADC_CALIBRATION_TIMEOUT_LOOPS;
    while (ADC_GetCalibrationStatus(ADC_INSTANCE))
    {
        if (--timeout == 0U)
        {
            ADC_Cmd(ADC_INSTANCE, DISABLE);
            return ADC_STATUS_CALIBRATION_TIMEOUT;
        }
    }

    return ADC_STATUS_OK;
}

/**
 * @brief  ADC DMA 初始化
 * @param  mem_address  数据存储内存地址（必须是32位对齐）
 * @details 配置 DMA 为外设到内存、半字传输、正常模式，使能传输完成中断
 */
void ADC_InitDma(uint32_t mem_address)
{
    DMA_InitTypeDef dma_init = {0};
    NVIC_InitTypeDef nvic_init = {0};

    RCC_HBPeriphClockCmd(ADC_DMA_RCC, ENABLE);

    DMA_DeInit(ADC_DMA_CHANNEL);

    dma_init.DMA_PeripheralBaseAddr = ADC_DMA_PERIPH_ADDR;
    dma_init.DMA_MemoryBaseAddr = mem_address;
    dma_init.DMA_DIR = DMA_DIR_PeripheralSRC;
    dma_init.DMA_BufferSize = ADC_BUFFER_SIZE;
    dma_init.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma_init.DMA_MemoryInc = DMA_MemoryInc_Enable;
    dma_init.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma_init.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    dma_init.DMA_Mode = DMA_Mode_Normal;
    dma_init.DMA_Priority = DMA_Priority_VeryHigh;
    dma_init.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(ADC_DMA_CHANNEL, &dma_init);

    DMA_ITConfig(ADC_DMA_CHANNEL, DMA_IT_TC, ENABLE);

    nvic_init.NVIC_IRQChannel = ADC_DMA_IRQ_CHANNEL;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 1;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

/**
 * @brief  ADC 外设初始化
 * @details 完整的 ADC 初始化流程：
 *          1. EN 引脚初始化
 *          2. ADC 基础配置与校准
 *          3. DMA 初始化
 *          4. 启动首次 DMA 传输验证硬件就绪
 *          5. 延时等待后停止连续转换
 */
adc_status_t ADC_InitPeripheral(void)
{
    adc_status_t status;

    ADC_InitEnablePin();

    status = ADC_InitBase();
    if (status != ADC_STATUS_OK)
    {
        ADC_SetEnablePin(DISABLE);
        return status;
    }

    ADC_InitDma((uint32_t)g_adc_buffer);
    ADC_ClearDmaFlag();
    DMA_ClearFlag(ADC_DMA_FLAG_TC);

    DMA_Cmd(ADC_DMA_CHANNEL, ENABLE);

    ADC_RegularChannelConfig(ADC_INSTANCE, ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);

    status = adc_wait_for_dma_completion();
    if (status != ADC_STATUS_OK)
    {
        ADC_StopDma();
        ADC_SetEnablePin(DISABLE);
        return status;
    }

    ADC_StopDma();

    return ADC_STATUS_OK;
}

/**
 * @brief  获取指定通道的 ADC 采样值（单次阻塞模式）
 * @param  channel  ADC 通道号
 * @retval 12位 ADC 转换结果（0-4095），超时返回0
 */
uint16_t ADC_GetChannelValue(uint8_t channel)
{
    if (channel > ADC_Channel_17)
        return 0;

    ADC_RegularChannelConfig(ADC_INSTANCE, channel, 1, ADC_SampleTime_CyclesMode7);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);

    uint32_t timeout = 10000;

    while (!ADC_GetFlagStatus(ADC_INSTANCE, ADC_FLAG_EOC))
    {
        if (--timeout == 0)
        {
            ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);
            return 0;
        }
    }

    return ADC_GetConversionValue(ADC_INSTANCE);
}

/* ═══════════════════════════════════════════════════
 *  DMA 传输管理
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  启动 ADC DMA 转换
 * @details 检查 DMA 空闲状态后执行完整的 DMA 传输启动流程
 */
void ADC_StartDma(void)
{
    if ((g_adc_dma_transfer_complete == 0) &&
        (DMA_GetCurrDataCounter(ADC_DMA_CHANNEL) > 0))
    {
        return;
    }

    ADC_InitDma((uint32_t)g_adc_buffer);
    ADC_ClearDmaFlag();
    DMA_ClearFlag(ADC_DMA_FLAG_TC);

    DMA_Cmd(ADC_DMA_CHANNEL, ENABLE);

    ADC_RegularChannelConfig(ADC_INSTANCE, ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);
}

/**
 * @brief  停止 ADC 转换
 * @details 依次禁用 ADC 软件转换和 DMA 通道，清除传输完成标志
 */
void ADC_StopDma(void)
{
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);

    DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);

    ADC_ClearDmaFlag();
}

/* ═══════════════════════════════════════════════════
 *  数据校准与电压转换
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  应用校准值到原始 ADC 数据
 * @param  raw_value  原始 ADC 采样值
 * @retval 校准后的 ADC 值，自动钳位到 [0, ADC_MAX_DIGITAL_VALUE]
 */
uint16_t ADC_ApplyCalibration(int16_t raw_value)
{
    int32_t calibrated = (int32_t)raw_value + g_adc_calibration_value;

    if (calibrated < 0)
    {
        return 0;
    }

    if (calibrated > ADC_MAX_DIGITAL_VALUE)
    {
        return ADC_MAX_DIGITAL_VALUE;
    }

    return (uint16_t)calibrated;
}

/**
 * @brief  获取电池电压值并返回采样状态
 * @details 通过 DMA 采样电池通道获取原始 ADC 值，以 VDD 电压作为固定
 *          参考电压换算为毫伏值。
 * @param  voltage_mv 电压输出地址（单位：mV），不得为 NULL
 */
adc_status_t ADC_GetVoltageChecked(uint16_t *voltage_mv)
{
    adc_status_t status;

    ADC_SetEnablePin(ENABLE);

    ADC_StartDma();

    status = adc_wait_for_dma_completion();
    if (status != ADC_STATUS_OK)
    {
        ADC_StopDma();
        ADC_SetEnablePin(DISABLE);
        return status;
    }

    uint16_t battery_raw = ADC_GetTrimmedAverage();

    ADC_ClearDmaFlag();

    *voltage_mv = ADC_ConvertToMillivolt(battery_raw, ADC_VREF_MV);

    *voltage_mv -= ADC_SAMPLING_COMPENSATION;

    return ADC_STATUS_OK;
}

/**
 * @brief  获取电池电压值（兼容接口）
 */
uint16_t ADC_GetVoltage(void)
{
    uint16_t voltage_mv = 0;

    (void)ADC_GetVoltageChecked(&voltage_mv);

    return voltage_mv;
}

/**
 * @brief  将 ADC 数字值转换为电压值（mV）
 * @param  adc_value  ADC 数字值
 * @param  vref_mv    参考电压（单位：mV）
 * @retval 电压值（单位：mV）
 */
uint16_t ADC_ConvertToMillivolt(uint16_t adc_value, uint16_t vref_mv)
{
    uint32_t temp = (uint32_t)adc_value * vref_mv;
    return (uint16_t)(temp / ADC_MAX_DIGITAL_VALUE);
}

/**
 * @brief  获取 DMA 缓冲区的去极值均值（含校准）
 * @details 剔除最大值与最小值后求均值，再 × 2 还原 PCB 2:1 分压后的实际电压
 * @retval 去极值校准后的平均值 × 2，数据未就绪返回 0
 */
uint16_t ADC_GetTrimmedAverage(void)
{
    if (g_adc_dma_transfer_complete == 0)
    {
        return 0;
    }

    uint16_t min_val = UINT16_MAX;
    uint16_t max_val = 0;
    uint8_t min_idx = 0;
    uint8_t max_idx = 0;

    for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++)
    {
        uint16_t val = g_adc_buffer[i];
        if (val < min_val)
        {
            min_val = val;
            min_idx = i;
        }
        if (val > max_val)
        {
            max_val = val;
            max_idx = i;
        }
    }

    uint32_t sum = 0;
    for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++)
    {
        if ((i == min_idx) || (i == max_idx))
        {
            continue;
        }
        sum += ADC_ApplyCalibration((int16_t)g_adc_buffer[i]);
    }

    return (uint16_t)((sum / (ADC_BUFFER_SIZE - 2)) * 2);
}
