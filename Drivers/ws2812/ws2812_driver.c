/**
 * @file ws2812_driver.c
 * @brief WS2812 LED驱动源文件
 * @version 1.0
 * @date 2026-02-05
 * 
 * @copyright Copyright (c) 2026
 * 
 * @note 使用TIM1 PWM+DMA方式驱动WS2812
 *       数据引脚: PA8 (TIM1_CH1)
 */

#include "ws2812_driver.h"
#include "ws2812.h"

extern uint16_t ws2812_buffer[WS2812_BUF_SIZE];
extern volatile uint8_t dma_transfer_complete;

/* DMA中断处理函数声明 */
void DMA1_Channel5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

/**
 * @brief GPIO初始化
 * @details 配置PA8为复用推挽输出模式 (TIM1_CH1)
 */
void WS2812_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    /* 使能GPIOA时钟 */
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
    
    /* 配置PA8为复用推挽输出 (TIM1_CH1) */
    GPIO_InitStructure.GPIO_Pin = WS2812_DATA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WS2812_DATA_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = WS2812_POWER_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WS2812_POWER_PORT, &GPIO_InitStructure);

    WS2812_POWER_OFF();
    //WS2812_POWER_ON();
}

/**
 * @brief 关闭WS2812电源
 */
void WS2812_POWER_OFF(void)
{
    WS2812_POWER_PORT->BCR = WS2812_POWER_PIN;
}

/**
 * @brief 打开WS2812电源
 */
void WS2812_POWER_ON(void)
{
    WS2812_POWER_PORT->BSHR = WS2812_POWER_PIN;
}


/**
 * @brief 定时器初始化
 * @details 配置TIM1为PWM模式，8MHz时钟频率
 */
void WS2812_TIM_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure = {0};
    TIM_OCInitTypeDef TIM_OCInitStructure = {0};
    
    /* 使能TIM1时钟 */
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_TIM1, ENABLE);
    
    /* 定时器基础配置 */
    TIM_TimeBaseStructure.TIM_Period = 10 - 1;      /* 周期 */
    TIM_TimeBaseStructure.TIM_Prescaler = SystemCoreClock / 8000000 - 1; /* 8MHz计数频率 */
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(WS2812_TIM, &TIM_TimeBaseStructure);
    
    /* PWM输出配置 */
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = 0;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(WS2812_TIM, &TIM_OCInitStructure);
    
    /* 使能预装载 */
    TIM_OC1PreloadConfig(WS2812_TIM, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(WS2812_TIM, ENABLE);

    /* 使能主输出 */
    TIM_CtrlPWMOutputs(WS2812_TIM, ENABLE);

    /* 使能TIM1 DMA请求 */
    TIM_DMACmd(WS2812_TIM, TIM_DMA_Update, ENABLE);

    /* 使能TIM1 */
    TIM_Cmd( TIM1, ENABLE);
}

/**
 * @brief DMA初始化
 * @details 配置DMA通道5用于TIM1_CH1数据传输
 */
void WS2812_DMA_Init(void)
{
    DMA_InitTypeDef DMA_InitStructure = {0};
    NVIC_InitTypeDef NVIC_InitStructure = {0};
    
    /* 使能DMA1时钟 */
    RCC_HBPeriphClockCmd(RCC_HBPeriph_DMA1, ENABLE);
    
    /* DMA通道5配置 (TIM1_CH1) */
    DMA_DeInit(DMA1_Channel5);
    DMA_Cmd( DMA1_Channel5, DISABLE);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&WS2812_TIM->CH1CVR;
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)ws2812_buffer;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize = WS2812_BUF_SIZE;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel5, &DMA_InitStructure);
    
    /* 使能DMA传输完成中断 */
    DMA_ITConfig(DMA1_Channel5, DMA_IT_TC, ENABLE);
    
    /* 配置DMA中断 */
    NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    dma_transfer_complete = 1;
}

/**
 * @brief DMA1通道5中断处理函数
 * @details 传输完成后关闭定时器和DMA，并设置完成标志
 */
void DMA1_Channel5_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA1_IT_TC5)) 
    {
        /* 传输完成，关闭定时器和DMA */
        TIM_Cmd(WS2812_TIM, DISABLE);
        DMA_Cmd(DMA1_Channel5, DISABLE);
        
        /* 清除中断标志 */
        DMA_ClearITPendingBit(DMA1_IT_TC5);

        /* 设置传输完成标志 */
        dma_transfer_complete = 1;
        //printf("dma_transfer_complete -- ok!!!\n");
    }
}