/**
 * @file    adc.c
 * @brief   ADC驱动程序实现
 * @details 实现CH32L103 ADC1的初始化、DMA传输、校准和数据转换功能
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-03-09
 * @copyright Copyright (c) 2026
 */

#include "adc.h"

/*============================================================================*/
/*                          全局变量定义区域                                    */
/*============================================================================*/

/** 
 * @brief ADC DMA传输完成标志 
 * @note  volatile修饰防止编译器优化，确保中断中正确更新
 */
volatile uint8_t g_adc_dma_transfer_complete = 0;

/** @brief ADC采样数据缓冲区（DMA目标地址） */
uint16_t g_adc_buffer[ADC_BUFFER_SIZE] = {0};

/** @brief ADC校准值（工厂校准或运行时校准） */
int16_t g_adc_calibration_value = 0;

/*============================================================================*/
/*                          私有函数前置声明                                    */
/*============================================================================*/

/**
 * @brief  延时函数（毫秒级，外部实现）
 * @param  ms: 延时毫秒数
 * @retval 无
 * @note   需在主程序中实现
 */
extern void Delay_Ms(uint32_t ms);

/*============================================================================*/
/*                          中断服务程序                                        */
/*============================================================================*/

/**
 * @brief  DMA1通道1中断服务程序（ADC DMA传输完成中断）
 * @param  无
 * @retval 无
 * @note   当DMA传输完成时触发，设置完成标志并禁用DMA通道
 * @warning 此函数为中断处理函数，应尽量简短，避免复杂操作
 */
void DMA1_Channel1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void DMA1_Channel1_IRQHandler(void)
{
    /* 检查DMA传输完成中断标志 */
    if (DMA_GetITStatus(DMA1_IT_TC1) != RESET) 
    {
        /* 清除中断标志位 */
        DMA_ClearITPendingBit(DMA1_IT_TC1);
        
        /* 设置传输完成标志（仅在未设置时设置，防止重复触发） */
        if (g_adc_dma_transfer_complete != 1) 
        {
            g_adc_dma_transfer_complete = 1;
            
            /* 禁用DMA通道，等待下次启动 */
            DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);
            //ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);
        }
    }
}

/*============================================================================*/
/*                          私有函数实现                                        */
/*============================================================================*/

/**
 * @brief  ADC Status引脚初始化
 * @details 配置ADC Status引脚推挽输出
 */
void ADC_Status_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(ADC_EN_GPIO_RCC,ENABLE);

    GPIO_InitStructure.GPIO_Pin = ADC_EN_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(ADC_EN_GPIO_PORT, &GPIO_InitStructure);

    GPIO_ResetBits(ADC_EN_GPIO_PORT,ADC_EN_GPIO_PIN);

    Delay_Ms(20);
}

/**
 * @brief  设置ADC使能引脚输出状态
 */
void ADC_Set_Out_Status(FunctionalState state)
{
    switch (state) 
    {
        case DISABLE:
            GPIO_ResetBits(ADC_EN_GPIO_PORT,ADC_EN_GPIO_PIN);
            Delay_Ms(20);
            break;

        case ENABLE:
            GPIO_SetBits(ADC_EN_GPIO_PORT,ADC_EN_GPIO_PIN);
            Delay_Ms(20);
            break;
    }
}

/**
 * @brief  ADC基础功能初始化
 * @details 配置ADC为独立模式、连续转换、右对齐、软件触发
 */
void ADC_Base_Init(void)
{
    ADC_InitTypeDef adc_init_structure = {0};
    GPIO_InitTypeDef gpio_init_structure = {0};
    
    /* 使能GPIOA时钟 */
    RCC_PB2PeriphClockCmd(ADC_GPIO_RCC, ENABLE);
    /* 使能ADC1时钟 */
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_ADC1, ENABLE);
    /* 配置ADC时钟分频（PCLK2/8，确保ADC时钟不超过14MHz） */
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    /* 配置为模拟输入模式（高阻态，无上下拉） */
    gpio_init_structure.GPIO_Pin = ADC_GPIO_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(ADC_GPIO_PORT, &gpio_init_structure);
    
    /* 复位ADC寄存器到默认值 */
    ADC_DeInit(ADC_INSTANCE);

    /* 保存校准值供后续使用 */
    g_adc_calibration_value = Get_CalibrationValue(ADC_INSTANCE);

    /* 配置ADC参数 */
    adc_init_structure.ADC_Mode = ADC_Mode_Independent;         /* 独立模式 */
    adc_init_structure.ADC_ScanConvMode = DISABLE;              /* 单通道扫描 */
    adc_init_structure.ADC_ContinuousConvMode = ENABLE;         /* 连续转换 */
    adc_init_structure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; /* 软件触发 */
    adc_init_structure.ADC_DataAlign = ADC_DataAlign_Right;     /* 右对齐（12位） */
    adc_init_structure.ADC_NbrOfChannel = 1;                    /* 1个转换通道 */
    ADC_Init(ADC_INSTANCE, &adc_init_structure);
    
    /* 使能DMA请求（转换完成时自动触发DMA） */
    ADC_DMACmd(ADC_INSTANCE, ENABLE);
    
    /* 使能ADC外设 */
    ADC_Cmd(ADC_INSTANCE, ENABLE);

    /* 启用FIFO模式（CH32L103特有） */
    ADC_FIFO_Cmd(ADC_INSTANCE, ENABLE);
    
    /* 禁用缓冲区模式（使用FIFO替代） */
    ADC_BufferCmd(ADC_INSTANCE, DISABLE);

    /* 复位校准寄存器 */
    ADC_ResetCalibration(ADC_INSTANCE);
    /* 等待复位完成 */
    while (ADC_GetResetCalibrationStatus(ADC_INSTANCE));
    
    /* 启动校准 */
    ADC_StartCalibration(ADC_INSTANCE);
    /* 等待校准完成 */
    while (ADC_GetCalibrationStatus(ADC_INSTANCE));
}

/**
 * @brief  ADC DMA初始化
 * @param  mem_address: 数据存储内存地址（必须是32位对齐）
 * @details 配置DMA为外设到内存、半字传输、正常模式
 */
void ADC_DMA_Init(uint32_t mem_address)
{
    DMA_InitTypeDef dma_init_structure = {0};
    NVIC_InitTypeDef nvic_init_structure = {0};
    
    /* 使能DMA1时钟 */
    RCC_HBPeriphClockCmd(ADC_DMA_RCC, ENABLE);
    
    /* 复位DMA通道 */
    DMA_DeInit(ADC_DMA_CHANNEL);
    
    /* 配置DMA参数 */
    dma_init_structure.DMA_PeripheralBaseAddr = ADC_DMA_PERIPH_ADDR;    /* 外设地址：ADC数据寄存器 */
    dma_init_structure.DMA_MemoryBaseAddr = mem_address;                /* 内存地址：缓冲区 */
    dma_init_structure.DMA_DIR = DMA_DIR_PeripheralSRC;                 /* 方向：外设到内存 */
    dma_init_structure.DMA_BufferSize = ADC_BUFFER_SIZE;                /* 传输数据量 */
    dma_init_structure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;   /* 外设地址固定 */
    dma_init_structure.DMA_MemoryInc = DMA_MemoryInc_Enable;            /* 内存地址递增 */
    dma_init_structure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord; /* 半字（16位） */
    dma_init_structure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    dma_init_structure.DMA_Mode = DMA_Mode_Normal;                      /* 正常模式（非循环） */
    dma_init_structure.DMA_Priority = DMA_Priority_VeryHigh;            /* 最高优先级 */
    dma_init_structure.DMA_M2M = DMA_M2M_Disable;                       /* 非内存到内存 */
    DMA_Init(ADC_DMA_CHANNEL, &dma_init_structure);
    
    /* 使能DMA传输完成中断 */
    DMA_ITConfig(ADC_DMA_CHANNEL, DMA_IT_TC, ENABLE);
    
    /* 配置NVIC中断 */
    nvic_init_structure.NVIC_IRQChannel = ADC_DMA_IRQ_CHANNEL;
    nvic_init_structure.NVIC_IRQChannelPreemptionPriority = 1;          /* 抢占优先级1 */
    nvic_init_structure.NVIC_IRQChannelSubPriority = 2;                 /* 子优先级2 */
    nvic_init_structure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init_structure);
}

/*============================================================================*/
/*                          公有函数实现                                        */
/*============================================================================*/

/**
 * @brief  ADC外设初始化（不要做任何修改，避免初始化失败）
 * @details 完整的ADC初始化流程，包括GPIO、ADC基础配置、校准和DMA设置
 * @note   初始化完成后自动启动一次DMA转换并打印调试信息
 */
void ADC_Peripheral_Init(void)
{  
    /* ADC EN使能 */
    ADC_Status_Init();

    /* ADC基础配置 */
    ADC_Base_Init();
    
    /* DMA初始化 */
    ADC_DMA_Init((uint32_t)g_adc_buffer);

    /* 启动DMA传输 */
     DMA_Cmd(ADC_DMA_CHANNEL, ENABLE);
     
    /* 配置采样通道和采样时间 */
    ADC_RegularChannelConfig(ADC_INSTANCE, ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);
    
    /* 启动软件转换 */
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);
    
    /* 延时等待转换稳定（首次转换需要额外时间） */
    Delay_Ms(50);

    /* 停止连续转换（用户可根据需要选择是否停止） */
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);
    
    /* 调试输出：打印首次采样数据 */
    // printf("ADC Initialized. First sample data:\r\n");
    // for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++) 
    // {
    //     printf("  Channel[%d]: %04d (Calibrated: %04d)\r\n", 
    //            i, 
    //            g_adc_buffer[i], 
    //            ADC_Apply_Calibration((int16_t)g_adc_buffer[i]));
    //     Delay_Ms(10);
    // }

    // printf("ADC Init Complete. Calibration Value: %d\r\n", g_adc_calibration_value);

    // /* 初始化完成后会启用一次dma传输,并置位g_adc_dma_transfer_complete，初始化完成后一定要清理掉 */
    // g_adc_dma_transfer_complete = 0;
}

/**
 * @brief  启动ADC DMA转换
 * @details 检查DMA状态后启动新的转换序列
 * @note   如果DMA正在运行，则忽略本次启动请求
 */
void ADC_Start_DMA_Conversion(void)
{
    /* 检查DMA是否空闲 */
    if (g_adc_dma_transfer_complete == 0 && 
        DMA_GetCurrDataCounter(ADC_DMA_CHANNEL) > 0) {
        /* DMA正在传输中，忽略请求 */
        return;
    }
    
    /* 清除完成标志 */
    //g_adc_dma_transfer_complete = 0;
    
    /* 重新初始化DMA（重置计数器） */
    ADC_DMA_Init((uint32_t)g_adc_buffer);
    
    /* 使能DMA通道 */
    DMA_Cmd(ADC_DMA_CHANNEL, ENABLE);
    
    /* 配置采样通道 */
    ADC_RegularChannelConfig(ADC_INSTANCE, ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);
    
    /* 启动转换 */
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);
}

/**
 * @brief  停止ADC转换
 */
void ADC_Stop_Conversion(void)
{
    /* 禁用ADC转换 */
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, DISABLE);
    
    /* 禁用DMA */
    DMA_Cmd(ADC_DMA_CHANNEL, DISABLE);
    
    /* 清除标志 */
    g_adc_dma_transfer_complete = 0;
}

/**
 * @brief  获取指定通道的ADC采样值（单次模式）
 */
uint16_t ADC_Get_Channel_Value(uint8_t channel)
{
    /* 参数范围检查 */
    if (channel > ADC_Channel_17) 
        return 0;
    
    /* 配置通道 */
    ADC_RegularChannelConfig(ADC_INSTANCE, channel, 1, ADC_SampleTime_CyclesMode7);
    
    /* 启动转换 */
    ADC_SoftwareStartConvCmd(ADC_INSTANCE, ENABLE);
    
    /* 等待转换完成（EOC标志） */
    uint32_t timeout = 10000;

    while (!ADC_GetFlagStatus(ADC_INSTANCE, ADC_FLAG_EOC)) 
    {
        if (--timeout == 0) 
            return 0; /* 超时返回0 */
    }
    
    /* 获取并返回结果 */
    return ADC_GetConversionValue(ADC_INSTANCE);
}

/**
 * @brief  应用校准值到原始数据
 */
uint16_t ADC_Apply_Calibration(int16_t raw_value)
{
    int32_t calibrated = (int32_t)raw_value + g_adc_calibration_value;
    
    /* 边界保护 */
    if (calibrated < 0) 
        return 0;
    
    if (calibrated > ADC_MAX_DIGITAL_VALUE) 
        return ADC_MAX_DIGITAL_VALUE;
    
    
    return (uint16_t)calibrated;
}

/**
 * @brief 获取 ADC通道1 的ADC采样值（DMA模式）
 * 
 */
uint16_t ADC_DMA_Get_Value(void)
{
    uint16_t t_BAT_VAL;
    
    ADC_Set_Out_Status(ENABLE);

    /* 开启电压采样 */
    ADC_Start_DMA_Conversion();
    
    /* 等待转换完成（EOC标志） */
    uint32_t timeout = 10000;

    /* 等待ADC采样完成 */
    while (ADC_Is_DMA_Complete() != 1)
    {
        if (--timeout == 0) 
        {
            printf("timeout!!!!!");
            return 0; /* 超时返回0 */
        }
            
    }

    /* 转换成物理量（采样电压值 - 补偿值）*2（分压电阻） */
    t_BAT_VAL = ADC_To_Millivolt(ADC_Get_Buffer_Average_Trimming(),3300);

    t_BAT_VAL = t_BAT_VAL - ADC_SAMPLING_COMPENSATION;

    /* 清理ADC传输完成标志位*/
    g_adc_dma_transfer_complete = 0;

    return t_BAT_VAL; 
}

/**
 * @brief  ADC数字值转电压值
 */
uint16_t ADC_To_Millivolt(uint16_t adc_value, uint16_t vref_mv)
{
    /* 使用32位中间变量防止溢出 */
    uint32_t temp = (uint32_t)adc_value * vref_mv;
    return (uint16_t)(temp / ADC_MAX_DIGITAL_VALUE);
}

/**
 * @brief  计算缓冲区平均值
 */
uint16_t ADC_Get_Buffer_Average(void)
{
    /* 检查数据有效性 */
    if (g_adc_dma_transfer_complete == 0) 
        return 0; /* 数据未就绪 */

    uint32_t sum = 0;
    for (uint8_t i = 0; i < ADC_BUFFER_SIZE; i++) {
        sum += ADC_Apply_Calibration((int16_t)g_adc_buffer[i]);
    }
    
    return (uint16_t)(sum / ADC_BUFFER_SIZE);
}

/**
 * @brief 计算缓冲区平均值(去极值)
 */
uint16_t ADC_Get_Buffer_Average_Trimming(void)
{
    /* 检查数据有效性 */
    if (g_adc_dma_transfer_complete == 0) 
        return 0; /* 数据未就绪 */

    uint16_t t_adc_buffer[ADC_BUFFER_SIZE];

    /* 复制一份数据不破坏原始数据 */
    memcpy(t_adc_buffer,g_adc_buffer,sizeof(g_adc_buffer));
    
    /* 冒泡排序 */
    for (uint8_t i = 0; i < ADC_BUFFER_SIZE - 1; i++) 
    {
        for (uint8_t j = 0; j < ADC_BUFFER_SIZE - i - 1; j++) 
        {
            if (t_adc_buffer[j] > t_adc_buffer[j + 1]) 
            {
                uint16_t temp = t_adc_buffer[j];
                t_adc_buffer[j] = t_adc_buffer[j + 1];
                t_adc_buffer[j + 1] = temp;
            }
        }
    }

    uint32_t sum = 0;

    /* 去掉最小值和最大值后求平均 */
    for (uint8_t i = 1; i < (ADC_BUFFER_SIZE - 1); i++) 
        sum += ADC_Apply_Calibration((int16_t)t_adc_buffer[i]);

    uint16_t t_data = (sum / (ADC_BUFFER_SIZE - 2)) * 2;
    
    return t_data;
}