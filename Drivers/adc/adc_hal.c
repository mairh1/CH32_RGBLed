/**
 * @file    adc_hal.c
 * @brief   ADC 硬件抽象层（HAL）实现
 * @details 实现 CH32L103 ADC1 的底层硬件操作，包括：
 *          - 全局变量定义
 *          - DMA 中断服务程序
 *          - GPIO 初始化（EN 引脚）
 *          - ADC 基础配置与校准
 *          - DMA 配置
 *          - ADC 外设完整初始化
 *          - 单通道阻塞式采样
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#include "adc_hal.h"

/** @brief ADC DMA 传输完成标志 */
volatile uint8_t g_adc_dma_transfer_complete = 0;

/** @brief ADC 采样数据缓冲区（DMA 目标地址） */
uint16_t g_adc_buffer[ADC_BUFFER_SIZE] = {0};

/** @brief ADC 校准值（工厂校准或运行时校准） */
int16_t g_adc_calibration_value = 0;

extern void Delay_Ms(uint32_t ms);

/**
 * @brief  DMA1 通道1 中断服务程序（ADC DMA 传输完成中断）
 * @note   此函数为中断处理函数
 */
void DMA1_Channel1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void DMA1_Channel1_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA1_IT_TC1) != RESET)
    {
        DMA_ClearITPendingBit(DMA1_IT_TC1);

        if (g_adc_dma_transfer_complete != 1)
        {
            g_adc_dma_transfer_complete = 1;

            DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);
        }
    }
}

/**
 * @brief  ADC EN 引脚初始化
 * @details 配置 EN 引脚为推挽输出，初始输出低电平并延时 20ms 稳定
 */
void adc_init_enable_pin(void)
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
void adc_set_enable_pin(FunctionalState state)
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
void adc_init_base(void)
{
    ADC_InitTypeDef adc_init = {0};
    GPIO_InitTypeDef gpio_init = {0};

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

    ADC_TempSensorVrefintCmd(ENABLE);

    ADC_FIFO_Cmd(ADC_INSTANCE, ENABLE);

    ADC_BufferCmd(ADC_INSTANCE, DISABLE);

    ADC_ResetCalibration(ADC_INSTANCE);
    while (ADC_GetResetCalibrationStatus(ADC_INSTANCE));

    ADC_StartCalibration(ADC_INSTANCE);
    while (ADC_GetCalibrationStatus(ADC_INSTANCE));
}

/**
 * @brief  ADC DMA 初始化
 * @param  mem_address  数据存储内存地址（必须是32位对齐）
 * @details 配置 DMA 为外设到内存、半字传输、正常模式，使能传输完成中断
 */
void adc_init_dma(uint32_t mem_address)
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
void adc_init_peripheral(void)
{
    adc_init_enable_pin();

    adc_init_base();

    adc_init_dma((uint32_t)g_adc_buffer);

    DMA_Cmd(ADC_DMA_CHANNEL, ENABLE);

    ADC_RegularChannelConfig(ADC_INSTANCE, ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);

    Delay_Ms(50);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);
}

/**
 * @brief  获取指定通道的 ADC 采样值（单次阻塞模式）
 * @param  channel  ADC 通道号
 * @retval 12位 ADC 转换结果（0-4095），超时返回0
 */
uint16_t adc_get_channel_value(uint8_t channel)
{
    if (channel > ADC_Channel_17)
        return 0;

    ADC_RegularChannelConfig(ADC_INSTANCE, channel, 1, ADC_SampleTime_CyclesMode7);

    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);

    uint32_t timeout = 10000;

    while (!ADC_GetFlagStatus(ADC_INSTANCE, ADC_FLAG_EOC))
    {
        if (--timeout == 0)
            return 0;
    }

    return ADC_GetConversionValue(ADC_INSTANCE);
}
