/**
 * @file    ws2812_hal.c
 * @brief   WS2812 LED 驱动 HAL 源文件
 * @version 1.0
 * @date    2026-02-05
 * @note    使用 TIM1 PWM+DMA 方式驱动 WS2812，数据引脚: PA8 (TIM1_CH1)
 */

#include "ws2812_hal.h"
#include "ws2812.h"

void DMA1_Channel5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

/**
 * @brief  GPIO 初始化
 * @details 配置 PA8 为复用推挽输出模式 (TIM1_CH1)
 */
void ws2812_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);

    gpio_init.GPIO_Pin = WS2812_DATA_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WS2812_DATA_PORT, &gpio_init);

    gpio_init.GPIO_Pin = WS2812_POWER_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WS2812_POWER_PORT, &gpio_init);

    ws2812_power_off();
}

/**
 * @brief  关闭 WS2812 电源
 */
void ws2812_power_off(void)
{
    WS2812_POWER_PORT->BCR = WS2812_POWER_PIN;
}

/**
 * @brief  打开 WS2812 电源
 */
void ws2812_power_on(void)
{
    WS2812_POWER_PORT->BSHR = WS2812_POWER_PIN;
}

/**
 * @brief  定时器初始化
 * @details 配置 TIM1 为 PWM 模式，8MHz 时钟频率
 */
void ws2812_tim_init(void)
{
    TIM_TimeBaseInitTypeDef tim_base = {0};
    TIM_OCInitTypeDef tim_oc = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_TIM1, ENABLE);

    tim_base.TIM_Period = 10 - 1;
    tim_base.TIM_Prescaler = SystemCoreClock / 8000000 - 1;
    tim_base.TIM_ClockDivision = TIM_CKD_DIV1;
    tim_base.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(WS2812_TIM, &tim_base);

    tim_oc.TIM_OCMode = TIM_OCMode_PWM1;
    tim_oc.TIM_OutputState = TIM_OutputState_Enable;
    tim_oc.TIM_Pulse = 0;
    tim_oc.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(WS2812_TIM, &tim_oc);

    TIM_OC1PreloadConfig(WS2812_TIM, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(WS2812_TIM, ENABLE);

    TIM_CtrlPWMOutputs(WS2812_TIM, ENABLE);

    TIM_DMACmd(WS2812_TIM, TIM_DMA_Update, ENABLE);
}

/**
 * @brief  DMA 初始化
 * @details 配置 DMA 通道5 用于 TIM1_CH1 数据传输
 */
void ws2812_dma_init(void)
{
    DMA_InitTypeDef dma_init = {0};
    NVIC_InitTypeDef nvic_init = {0};

    RCC_HBPeriphClockCmd(RCC_HBPeriph_DMA1, ENABLE);

    DMA_DeInit(DMA1_Channel5);
    DMA_Cmd(DMA1_Channel5, DISABLE);
    dma_init.DMA_PeripheralBaseAddr = (uint32_t)&WS2812_TIM->CH1CVR;
    dma_init.DMA_MemoryBaseAddr = (uint32_t)ws2812_get_buffer();
    dma_init.DMA_DIR = DMA_DIR_PeripheralDST;
    dma_init.DMA_BufferSize = WS2812_BUF_SIZE;
    dma_init.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma_init.DMA_MemoryInc = DMA_MemoryInc_Enable;
    dma_init.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma_init.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    dma_init.DMA_Mode = DMA_Mode_Normal;
    dma_init.DMA_Priority = DMA_Priority_VeryHigh;
    dma_init.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel5, &dma_init);

    DMA_ITConfig(DMA1_Channel5, DMA_IT_TC, ENABLE);

    nvic_init.NVIC_IRQChannel = DMA1_Channel5_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 2;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);

    ws2812_notify_dma_complete();
}

/**
 * @brief  DMA1 通道5 中断处理函数
 * @details 传输完成后关闭定时器和 DMA，并设置完成标志
 */
void DMA1_Channel5_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA1_IT_TC5))
    {
        TIM_Cmd(WS2812_TIM, DISABLE);
        DMA_Cmd(DMA1_Channel5, DISABLE);

        DMA_ClearITPendingBit(DMA1_IT_TC5);

        ws2812_notify_dma_complete();
    }
}
