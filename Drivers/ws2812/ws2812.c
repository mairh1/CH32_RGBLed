/**
 * @file ws2812.c
 * @brief WS2812 LED驱动源文件
 * @version 2.0
 * @date 2026-02-05
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "ws2812.h"
#include "ws2812_hal.h"
#include "ws2812_effects.h"
#include <string.h>
#include <stdio.h>

/* 私有全局变量 ----------------------------------------------------------*/
static volatile uint8_t dma_transfer_complete = 1;

static uint16_t ws2812_buffer[WS2812_BUF_SIZE];

static HSVColor_t led_colors[WS2812_NUM_LEDS];

static const uint8_t bit_to_pwm[2] = { WS2812_T0H_CYCLES, WS2812_T1H_CYCLES };

/* 私有函数声明 ----------------------------------------------------------*/
static void WS2812_HSVtoRGB(HSVColor_t hsv, RGBColor_t *rgb);
static void WS2812_UpdateBuffer(void);
static HSVColor_t WS2812_ClampHSV(HSVColor_t hsv);

/**
 * @brief 限制HSV颜色范围
 * 
 * @param hsv 输入HSV颜色
 * @return 限制后的HSV颜色
 */
static HSVColor_t WS2812_ClampHSV(HSVColor_t hsv)
{
    hsv.hue = hsv.hue % 360;
    if (hsv.saturation > 255) hsv.saturation = 255;
    if (hsv.value > 255) hsv.value = 255;
    return hsv;
}

/**
 * @brief WS2812驱动初始化
 */
void WS2812_Init(void)
{ 
    WS2812_GPIO_Init();
    WS2812_TIM_Init();
    WS2812_DMA_Init();
    
    memset(led_colors, 0, sizeof(led_colors));
    
    WS2812_UpdateBuffer();
    WS2812_Update();
}

/**
 * @brief 设置单个LED的HSV颜色
 */
void WS2812_SetHSV(uint16_t index, HSVColor_t hsv)
{
    if (index >= WS2812_NUM_LEDS) 
        return;
    
    led_colors[index] = WS2812_ClampHSV(hsv);
}

/**
 * @brief 设置所有LED的HSV颜色
 */
void WS2812_SetAllHSV(HSVColor_t hsv)
{
    hsv = WS2812_ClampHSV(hsv);
    
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        led_colors[i] = hsv;
}

/**
 * @brief 设置单个LED的RGB颜色
 */
void WS2812_SetRGB(uint16_t index, RGBColor_t rgb)
{
    if (index >= WS2812_NUM_LEDS) 
        return;
    
    HSVColor_t hsv;
    hsv.hue = 0;
    hsv.saturation = 0;
    hsv.value = rgb.r;
    
    if (rgb.r == rgb.g && rgb.g == rgb.b)
    {
        hsv.hue = 0;
        hsv.saturation = 0;
        hsv.value = rgb.r;
    }
    else
    {
        uint8_t rgb_max = rgb.r > rgb.g ? (rgb.r > rgb.b ? rgb.r : rgb.b) : (rgb.g > rgb.b ? rgb.g : rgb.b);
        uint8_t rgb_min = rgb.r < rgb.g ? (rgb.r < rgb.b ? rgb.r : rgb.b) : (rgb.g < rgb.b ? rgb.g : rgb.b);
        uint8_t delta = rgb_max - rgb_min;
        
        hsv.value = rgb_max;
        hsv.saturation = (uint8_t)((uint16_t)delta * 255 / rgb_max);
        
        if (rgb_max == rgb.r)
            hsv.hue = (uint16_t)(rgb.g - rgb.b) * 60 / delta;
        else if (rgb_max == rgb.g)
            hsv.hue = 120 + (uint16_t)(rgb.b - rgb.r) * 60 / delta;
        else
            hsv.hue = 240 + (uint16_t)(rgb.r - rgb.g) * 60 / delta;
        
        if ((int16_t)hsv.hue < 0)
            hsv.hue += 360;
    }
    
    led_colors[index] = WS2812_ClampHSV(hsv);
}

/**
 * @brief 设置所有LED的RGB颜色
 */
void WS2812_SetAllRGB(RGBColor_t rgb)
{
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        WS2812_SetRGB(i, rgb);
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
 * @brief LED灯串亮度从零渐变到目标值（定点运算）
 */
void WS2812_BrightnessFadeIn(HSVColor_t target_hsv, uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0) 
        steps = 1;
    
    target_hsv = WS2812_ClampHSV(target_hsv);
    
    for (uint16_t step = 0; step <= steps; step++) 
    {
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        {
            HSVColor_t current_color;
            current_color.hue = target_hsv.hue;
            current_color.saturation = target_hsv.saturation;
            current_color.value = (uint8_t)((uint32_t)target_hsv.value * step / steps);
            
            WS2812_SetHSV(i, current_color);
        }
        
        WS2812_Update();
        
        if (delay_ms > 0) 
            Delay_Ms(delay_ms);
    }
}

/**
 * @brief LED灯串亮度渐变熄灭（定点运算）
 */
void WS2812_FadeOut(uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0) 
        steps = 1;  
    
    HSVColor_t current_colors[WS2812_NUM_LEDS];
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        current_colors[i] = led_colors[i];
    
    for (uint16_t step = 1; step <= steps; step++) 
    {
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) 
        {
            HSVColor_t hsv = current_colors[i];
            hsv.value = (uint8_t)((uint32_t)current_colors[i].value * (steps - step) / steps);
            WS2812_SetHSV(i, hsv);
        }
        
        WS2812_Update();
        
        if (delay_ms > 0) 
            Delay_Ms(delay_ms);
    }
    
    WS2812_ClearAll();
    WS2812_Update();
}

/**
 * @brief 单个LED亮度从零渐变到目标值（定点运算）
 */
void WS2812_LED_BrightnessFadeIn(uint16_t index, HSVColor_t target_hsv, 
                                  uint16_t steps, uint16_t delay_ms)
{
    if (index >= WS2812_NUM_LEDS || steps == 0)
        return;
    
    target_hsv = WS2812_ClampHSV(target_hsv);
    
    for (uint16_t step = 0; step <= steps; step++) 
    {
        HSVColor_t current_color;
        current_color.hue = target_hsv.hue;
        current_color.saturation = target_hsv.saturation;
        current_color.value = (uint8_t)((uint32_t)target_hsv.value * step / steps);
        
        WS2812_SetHSV(index, current_color);
        WS2812_Update();
        
        if (delay_ms > 0) 
            Delay_Ms(delay_ms);
    }
}

/**
 * @brief 渐变设置所有LED的颜色（定点运算 + 最短弧色相插值）
 */
void WS2812_FadeToColor(HSVColor_t target_hsv, uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0)
        steps = 1;
    
    HSVColor_t start_colors[WS2812_NUM_LEDS];
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        start_colors[i] = led_colors[i];
    
    target_hsv = WS2812_ClampHSV(target_hsv);
    
    for (uint16_t step = 0; step <= steps; step++)
    {
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        {
            HSVColor_t hsv;
            
            int16_t delta_hue = (int16_t)target_hsv.hue - (int16_t)start_colors[i].hue;
            if (delta_hue > 180)  delta_hue -= 360;
            if (delta_hue < -180) delta_hue += 360;
            
            hsv.hue = (uint16_t)((int32_t)start_colors[i].hue + 
                                  (int32_t)delta_hue * step / steps + 360) % 360;
            hsv.saturation = (uint8_t)((uint32_t)start_colors[i].saturation + 
                                       (int32_t)((int16_t)target_hsv.saturation - (int16_t)start_colors[i].saturation) * step / steps);
            hsv.value = (uint8_t)((uint32_t)start_colors[i].value + 
                                   (int32_t)((int16_t)target_hsv.value - (int16_t)start_colors[i].value) * step / steps);
            
            WS2812_SetHSV(i, hsv);
        }
        
        WS2812_Update();
        
        if (delay_ms > 0) 
            Delay_Ms(delay_ms);
    }
}

/**
 * @brief 更新LED显示（带DMA超时保护）
 */
void WS2812_Update(void)
{
    uint32_t timeout = 100000;
    while (!dma_transfer_complete) 
    {
        if (--timeout == 0)
        {
            dma_transfer_complete = 1;
            break;
        }
    }
    
    DMA_Cmd(DMA1_Channel5, DISABLE);
    TIM_Cmd(WS2812_TIM, DISABLE);
    
    WS2812_UpdateBuffer();
    
    dma_transfer_complete = 0;
    DMA_SetCurrDataCounter(DMA1_Channel5, WS2812_BUF_SIZE);
    DMA_Cmd(DMA1_Channel5, ENABLE);
    TIM_Cmd(WS2812_TIM, ENABLE);
}

/**
 * @brief 获取LED数量
 */
uint16_t WS2812_GetNumLeds(void)
{
    return WS2812_NUM_LEDS;
}

/**
 * @brief 获取单个LED的HSV颜色
 */
void WS2812_GetHSV(uint16_t index, HSVColor_t *hsv)
{
    if (index >= WS2812_NUM_LEDS || hsv == NULL)
        return;

    *hsv = led_colors[index];
}

/**
 * @brief 获取DMA传输缓冲区指针
 */
uint16_t* WS2812_GetBuffer(void)
{
    return ws2812_buffer;
}

/**
 * @brief 通知DMA传输完成
 */
void WS2812_NotifyDmaComplete(void)
{
    dma_transfer_complete = 1;
}

/**
 * @brief HSV转RGB颜色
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
 * @brief 更新DMA缓冲区（查表优化）
 */
static void WS2812_UpdateBuffer(void)
{
    uint32_t buf_index = 0;
    
    for (uint16_t led = 0; led < WS2812_NUM_LEDS; led++) 
    {
        RGBColor_t rgb;
        
        WS2812_HSVtoRGB(led_colors[led], &rgb);
        
        uint32_t color_data = ((uint32_t)rgb.g << 16) | 
                              ((uint32_t)rgb.r << 8) | 
                               (uint32_t)rgb.b;
        
        for (int8_t bit = 23; bit >= 0; bit--) 
        {
            ws2812_buffer[buf_index++] = bit_to_pwm[(color_data >> bit) & 1];
        }
    }
    
    for (uint16_t i = 0; i < WS2812_RESET_CYCLES; i++) 
    {
        ws2812_buffer[buf_index++] = 0;
    }
}

/*============================================================================*/
/*                          电源时序控制                                        */
/*============================================================================*/

/** @brief WS2812 电源开启后的稳定等待时间 (ms) */
#define WS2812_POWERON_DELAY_MS 50

/**
 * @brief  WS2812 电源开启时序
 * @details 打开 DCDC 电源后等待电压稳定，再继续后续操作
 */
void ws2812_power_on_sequence(void)
{
    WS2812_PowerOn();
    Delay_Ms(WS2812_POWERON_DELAY_MS);
    printf("DCDC 5V Power--ON \n");
}

/**
 * @brief  WS2812 电源关闭时序
 * @details 先停止特效，再关闭 DCDC 电源
 */
void ws2812_power_off_sequence(void)
{
    WS2812_Effects_Stop();
    WS2812_PowerOff();
    printf("DCDC 5V Power--OFF \n");
}
