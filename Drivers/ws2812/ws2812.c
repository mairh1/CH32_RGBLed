/**
 * @file ws2812.c
 * @brief WS2812 LED驱动源文件
 * @version 1.0
 * @date 2026-02-05
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "ws2812.h"
#include "ws2812_driver.h"

/* 私有全局变量 ----------------------------------------------------------*/
volatile uint8_t dma_transfer_complete = 1; /**< DMA传输完成标志 */

/** DMA传输缓冲区 */
uint16_t ws2812_buffer[WS2812_BUF_SIZE] = {0};

/** LED颜色缓存 (HSV格式) */
HSVColor_t led_colors[WS2812_NUM_LEDS];

/* 私有函数声明 ----------------------------------------------------------*/
static void WS2812_HSVtoRGB(HSVColor_t hsv, RGBColor_t *rgb);
static void WS2812_UpdateBuffer(void);

/**
 * @brief WS2812驱动初始化
 * @details 初始化GPIO、定时器、DMA，并清空LED缓存
 */
void WS2812_Init(void)
{ 
    /* 初始化GPIO */
    WS2812_GPIO_Init();
    
    /* 初始化定时器 */
    WS2812_TIM_Init();
    
    /* 初始化DMA */
    WS2812_DMA_Init();
    
    /* 清空颜色缓存 */
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
    {
        led_colors[i].hue = 0;
        led_colors[i].saturation = 0;
        led_colors[i].value = 0;
    }
    
    /* 更新缓冲区并显示 */
    WS2812_UpdateBuffer();
    WS2812_Update();
}

/**
 * @brief 设置单个LED的HSV颜色
 * 
 * @param index LED索引 (0 ~ WS2812_NUM_LEDS-1)
 * @param hsv HSV颜色值
 */
void WS2812_SetHSV(uint16_t index, HSVColor_t hsv)
{
    if (index >= WS2812_NUM_LEDS) 
        return;
    
    /* 限制输入范围 */
    hsv.hue = hsv.hue % 360;
    if (hsv.saturation > 255) hsv.saturation = 255;
    if (hsv.value > 255) hsv.value = 255;
    
    /* 保存颜色 */
    led_colors[index] = hsv;
}

/**
 * @brief 设置所有LED的HSV颜色
 * 
 * @param hsv HSV颜色值
 */
void WS2812_SetAllHSV(HSVColor_t hsv)
{
    /* 限制输入范围 */
    hsv.hue = hsv.hue % 360;
    if (hsv.saturation > 255) hsv.saturation = 255;
    if (hsv.value > 255) hsv.value = 255;
    
    /* 设置所有LED */
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        led_colors[i] = hsv;
}

/**
 * @brief 清除所有LED（关闭）
 */
void WS2812_ClearAll(void)
{
    HSVColor_t black = {0, 0, 0};
    WS2812_SetAllHSV(black);
}

/**
 * @brief LED灯串亮度从零渐变到目标值
 */
void WS2812_BrightnessFadeIn(HSVColor_t target_hsv, uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0) 
        steps = 1;
    
    /* 确保目标颜色参数有效 */
    target_hsv.hue = target_hsv.hue % 360;
    if (target_hsv.saturation > 255) target_hsv.saturation = 255;
    if (target_hsv.value > 255) target_hsv.value = 255;
    
    /* 渐变过程：亮度从0逐步增加到目标值 */
    for (uint16_t step = 0; step <= steps; step++) 
    {
        /* 计算当前亮度系数 (0.0 -> 1.0) */
        float brightness_factor = (float)step / (float)steps;
        
        /* 设置所有LED的颜色，亮度逐步增加 */
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        {
            HSVColor_t current_color;
            
            /* 保持色相和饱和度不变，只改变亮度 */
            current_color.hue = target_hsv.hue;
            current_color.saturation = target_hsv.saturation;
            current_color.value = (uint8_t)(target_hsv.value * brightness_factor);
            
            WS2812_SetHSV(i, current_color);
        }
        
        /* 更新显示 */
        WS2812_Update();
        
        /* 延时控制渐变速度 */
        if (delay_ms > 0) 
        {
            Delay_Ms(delay_ms);
        }
    }
}

/**
 * @brief LED灯串亮度渐变熄灭
 */
void WS2812_FadeOut(uint16_t steps, uint16_t delay_ms)
{
    /* 防止除以0 */
    if (steps == 0) 
        steps = 1;  
    
    /* 保存当前所有LED的颜色 */
    HSVColor_t current_colors[WS2812_NUM_LEDS];
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        current_colors[i] = led_colors[i];
    
    /* 渐变降低亮度 */
    for (uint16_t step = 1; step <= steps; step++) 
    {
        /* 计算当前步的亮度系数 (1.0 -> 0.0) */
        float factor = 1.0f - (float)step / (float)steps;
        
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        {
            HSVColor_t hsv = current_colors[i];
            
            /* 保持色相和饱和度不变，仅降低亮度 */
            hsv.value = (uint8_t)(current_colors[i].value * factor);
            
            /* 更新LED颜色 */
            WS2812_SetHSV(i, hsv);
        }
        
        /* 更新显示 */
        WS2812_Update();
        
        /* 延时，控制渐变速度 */
        if (delay_ms > 0) 
        {
            Delay_Ms(delay_ms);
            // /* 这里使用简单的延时，实际项目中建议使用系统滴答定时器 */
            // for (volatile uint32_t i = 0; i < delay_ms * 8000; i++) 
            // {
            //     __NOP();
            // }
        }
    }
    
    /* 最后确保完全熄灭 */
    WS2812_ClearAll();
    WS2812_Update();
}

/**
 * @brief 单个LED亮度从零渐变到目标值
 */
void WS2812_LED_BrightnessFadeIn(uint16_t index, HSVColor_t target_hsv, 
                                  uint16_t steps, uint16_t delay_ms)
{
    if (index >= WS2812_NUM_LEDS || steps == 0) {
        return;
    }
    
    target_hsv.hue = target_hsv.hue % 360;
    if (target_hsv.saturation > 255) target_hsv.saturation = 255;
    if (target_hsv.value > 255) target_hsv.value = 255;
    
    for (uint16_t step = 0; step <= steps; step++) 
    {
        float brightness_factor = (float)step / (float)steps;
        
        HSVColor_t current_color;
        current_color.hue = target_hsv.hue;
        current_color.saturation = target_hsv.saturation;
        current_color.value = (uint8_t)(target_hsv.value * brightness_factor);
        
        WS2812_SetHSV(index, current_color);
        WS2812_Update();
        
        if (delay_ms > 0) 
        {
            Delay_Ms(delay_ms);
        }
    }
}

/**
 * @brief 渐变设置所有LED的颜色
 * @details 从当前颜色渐变到目标颜色
 * 
 * @param target_hsv 目标HSV颜色
 * @param steps 渐变步数
 * @param delay_ms 每步延时（毫秒）
 */
void WS2812_FadeToColor(HSVColor_t target_hsv, uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0) {
        steps = 1;
    }
    
    /* 保存当前颜色 */
    HSVColor_t start_colors[WS2812_NUM_LEDS];
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) {
        start_colors[i] = led_colors[i];
    }
    
    /* 限制目标颜色范围 */
    target_hsv.hue = target_hsv.hue % 360;
    if (target_hsv.saturation > 255) target_hsv.saturation = 255;
    if (target_hsv.value > 255) target_hsv.value = 255;
    
    /* 渐变过程 */
    for (uint16_t step = 0; step <= steps; step++) {
        float factor = (float)step / (float)steps;
        
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) {
            HSVColor_t hsv;
            
            /* 线性插值 */
            hsv.hue = (uint16_t)(start_colors[i].hue + 
                               (int16_t)(target_hsv.hue - start_colors[i].hue) * factor);
            hsv.saturation = (uint8_t)(start_colors[i].saturation + 
                                     (int16_t)(target_hsv.saturation - start_colors[i].saturation) * factor);
            hsv.value = (uint8_t)(start_colors[i].value + 
                                (int16_t)(target_hsv.value - start_colors[i].value) * factor);
            
            /* 处理色相循环 */
            if (hsv.hue >= 360) hsv.hue %= 360;
            
            WS2812_SetHSV(i, hsv);
        }
        
        WS2812_Update();
        
        if (delay_ms > 0) 
        {
            // for (volatile uint32_t j = 0; j < delay_ms * 8000; j++) 
            // {
            //     __NOP();
            // }
            Delay_Ms(delay_ms);
        }
    }
}

/**
 * @brief 更新LED显示
 * @details 将内存中的颜色数据通过DMA发送到LED灯带
 */
void WS2812_Update(void)
{
    /* 等待上一次DMA传输完成 */
    while (!dma_transfer_complete) 
    {
        __NOP();
        //Delay_Ms(100);
        //printf("!dma_transfer_complete\n");
    }
    
    /* 更新缓冲区 */
    WS2812_UpdateBuffer();
    
    /* 启动DMA传输 */
    dma_transfer_complete = 0;
    DMA_SetCurrDataCounter(DMA1_Channel5, WS2812_BUF_SIZE);
    DMA_Cmd(DMA1_Channel5, ENABLE);
    TIM_Cmd(WS2812_TIM, ENABLE);
}

/**
 * @brief 获取LED数量
 * 
 * @return LED数量
 */
uint16_t WS2812_GetNumLeds(void)
{
    return WS2812_NUM_LEDS;
}

/**
 * @brief 获取单个LED的HSV颜色
 *
 * @param index LED索引
 * @param hsv HSV颜色指针（输出）
 */
void WS2812_GetHSV(uint16_t index, HSVColor_t *hsv)
{
    if (index >= WS2812_NUM_LEDS || hsv == NULL)
        return;

    *hsv = led_colors[index];
}

/**
 * @brief HSV转RGB颜色
 * @details 将HSV颜色空间转换为RGB颜色空间
 * 
 * @param hsv HSV颜色值
 * @param rgb RGB颜色指针（输出）
 */
static void WS2812_HSVtoRGB(HSVColor_t hsv, RGBColor_t *rgb)
{
    uint8_t region, remainder, p, q, t;
    uint16_t h = hsv.hue;
    uint8_t s = hsv.saturation;
    uint8_t v = hsv.value;

    if (s == 0) {
        rgb->r = v;
        rgb->g = v;
        rgb->b = v;
        return;
    }

    region = h / 60;
    remainder = (h % 60) * 4;

    p = (v * (255 - s)) >> 8;
    q = (v * (255 - ((s * remainder) >> 8))) >> 8;
    t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;

    switch (region) {
        case 0:
            rgb->r = v; rgb->g = t; rgb->b = p;
            break;
        case 1:
            rgb->r = q; rgb->g = v; rgb->b = p;
            break;
        case 2:
            rgb->r = p; rgb->g = v; rgb->b = t;
            break;
        case 3:
            rgb->r = p; rgb->g = q; rgb->b = v;
            break;
        case 4:
            rgb->r = t; rgb->g = p; rgb->b = v;
            break;
        default:
            rgb->r = v; rgb->g = p; rgb->b = q;
            break;
    }
}

/**
 * @brief 更新DMA缓冲区
 * @details 将HSV颜色数据转换为WS2812时序数据
 */
static void WS2812_UpdateBuffer(void)
{
    uint32_t buf_index = 0;
    
    /* 遍历所有LED */
    for (uint16_t led = 0; led < WS2812_NUM_LEDS; led++) 
    {
        RGBColor_t rgb;
        
        /* HSV转RGB */
        WS2812_HSVtoRGB(led_colors[led], &rgb);
        
        /* 将RGB数据转换为WS2812时序数据 */
        uint32_t color_data = ((uint32_t)rgb.g << 16) | 
                              ((uint32_t)rgb.r << 8) | 
                               (uint32_t)rgb.b;
        
        /* 处理24位颜色数据 (GRB顺序) */
        for (int8_t bit = 23; bit >= 0; bit--) 
        {
            if (color_data & (1 << bit)) 
                ws2812_buffer[buf_index] = WS2812_T1H_CYCLES;
            else 
                ws2812_buffer[buf_index] = WS2812_T0H_CYCLES;

            buf_index++;
        }
    }
    
    /* 添加RESET信号 */
    for (uint16_t i = 0; i < WS2812_RESET_CYCLES; i++) 
    {
        ws2812_buffer[buf_index] = 0;
        buf_index++;
    }
}