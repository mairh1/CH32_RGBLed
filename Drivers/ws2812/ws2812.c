/**
 * @file    ws2812.c
 * @brief   WS2812 LED 驱动源文件
 * @version 2.0
 * @date    2026-02-05
 */

#include "ws2812.h"
#include "ws2812_hal.h"
#include "ws2812_effects.h"
#include <string.h>
#include <stdio.h>

static volatile uint8_t dma_transfer_complete = 1;

static uint16_t ws2812_buffer[WS2812_BUF_SIZE];

static hsv_color_t led_colors[WS2812_NUM_LEDS];

static const uint8_t bit_to_pwm[2] = { WS2812_T0H_CYCLES, WS2812_T1H_CYCLES };

static hsv_color_t ws2812_clamp_hsv(hsv_color_t hsv);

static void ws2812_hsv_to_rgb(hsv_color_t hsv, rgb_color_t *rgb)
{
    uint8_t region, remainder_p, p, q, t;

    if (hsv.saturation == 0) {
        rgb->r = hsv.value;
        rgb->g = hsv.value;
        rgb->b = hsv.value;
        return;
    }

    region = (uint8_t)(hsv.hue / 60);
    remainder_p = (uint8_t)((uint32_t)(hsv.hue % 60) * 255 / 60);

    p = (uint8_t)((uint32_t)hsv.value * (255 - hsv.saturation) / 255);
    q = (uint8_t)((uint32_t)hsv.value * (255 - ((uint32_t)hsv.saturation * remainder_p / 255)) / 255);
    t = (uint8_t)((uint32_t)hsv.value * (255 - ((uint32_t)hsv.saturation * (255 - remainder_p) / 255)) / 255);

    switch (region) {
        case 0: rgb->r = hsv.value; rgb->g = t; rgb->b = p; break;
        case 1: rgb->r = q; rgb->g = hsv.value; rgb->b = p; break;
        case 2: rgb->r = p; rgb->g = hsv.value; rgb->b = t; break;
        case 3: rgb->r = p; rgb->g = q; rgb->b = hsv.value; break;
        case 4: rgb->r = t; rgb->g = p; rgb->b = hsv.value; break;
        default: rgb->r = hsv.value; rgb->g = p; rgb->b = q; break;
    }
}

static void ws2812_update_buffer(void)
{
    uint32_t buf_idx = 0;
    rgb_color_t rgb;

    for (uint16_t led = 0; led < WS2812_NUM_LEDS; led++)
    {
        ws2812_hsv_to_rgb(led_colors[led], &rgb);

        for (int8_t bit = 7; bit >= 0; bit--)
            ws2812_buffer[buf_idx++] = bit_to_pwm[(rgb.g >> bit) & 1];
        for (int8_t bit = 7; bit >= 0; bit--)
            ws2812_buffer[buf_idx++] = bit_to_pwm[(rgb.r >> bit) & 1];
        for (int8_t bit = 7; bit >= 0; bit--)
            ws2812_buffer[buf_idx++] = bit_to_pwm[(rgb.b >> bit) & 1];
    }

    for (uint16_t i = 0; i < WS2812_RESET_CYCLES; i++)
        ws2812_buffer[buf_idx++] = 0;
}

/**
 * @brief  限制 HSV 颜色范围
 */
static hsv_color_t ws2812_clamp_hsv(hsv_color_t hsv)
{
    hsv.hue = hsv.hue % 360;
    if (hsv.saturation > 255) hsv.saturation = 255;
    if (hsv.value > 255) hsv.value = 255;
    return hsv;
}

/**
 * @brief  WS2812 驱动初始化
 */
void ws2812_init(void)
{
    ws2812_gpio_init();
    ws2812_tim_init();
    ws2812_dma_init();

    memset(led_colors, 0, sizeof(led_colors));

    ws2812_update_buffer();
    ws2812_update();
}

/**
 * @brief  设置单个 LED 的 HSV 颜色
 */
void ws2812_set_hsv(uint16_t index, hsv_color_t hsv)
{
    if (index >= WS2812_NUM_LEDS)
        return;

    led_colors[index] = ws2812_clamp_hsv(hsv);
}

/**
 * @brief  设置所有 LED 的 HSV 颜色
 */
void ws2812_set_all_hsv(hsv_color_t hsv)
{
    hsv = ws2812_clamp_hsv(hsv);

    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        led_colors[i] = hsv;
}

/**
 * @brief  设置单个 LED 的 RGB 颜色
 */
void ws2812_set_rgb(uint16_t index, rgb_color_t rgb)
{
    if (index >= WS2812_NUM_LEDS)
        return;

    hsv_color_t hsv;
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

    led_colors[index] = ws2812_clamp_hsv(hsv);
}

/**
 * @brief  设置所有 LED 的 RGB 颜色
 */
void ws2812_set_all_rgb(rgb_color_t rgb)
{
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        ws2812_set_rgb(i, rgb);
}

/**
 * @brief  清除所有 LED（关闭）
 */
void ws2812_clear_all(void)
{
    hsv_color_t black = {0, 0, 0};
    ws2812_set_all_hsv(black);
}

/**
 * @brief  LED 灯串亮度从零渐变到目标值（定点运算）
 */
void ws2812_brightness_fade_in(hsv_color_t target_hsv, uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0)
        steps = 1;

    target_hsv = ws2812_clamp_hsv(target_hsv);

    for (uint16_t step = 0; step <= steps; step++)
    {
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        {
            hsv_color_t cur;
            cur.hue = target_hsv.hue;
            cur.saturation = target_hsv.saturation;
            cur.value = (uint8_t)((uint32_t)target_hsv.value * step / steps);

            ws2812_set_hsv(i, cur);
        }

        ws2812_update();

        if (delay_ms > 0)
            Delay_Ms(delay_ms);
    }
}

/**
 * @brief  LED 灯串亮度渐变熄灭（定点运算）
 */
void ws2812_fade_out(uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0)
        steps = 1;

    hsv_color_t cur_colors[WS2812_NUM_LEDS];
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        cur_colors[i] = led_colors[i];

    for (uint16_t step = 1; step <= steps; step++)
    {
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        {
            hsv_color_t hsv = cur_colors[i];
            hsv.value = (uint8_t)((uint32_t)cur_colors[i].value * (steps - step) / steps);
            ws2812_set_hsv(i, hsv);
        }

        ws2812_update();

        if (delay_ms > 0)
            Delay_Ms(delay_ms);
    }

    ws2812_clear_all();
    ws2812_update();
}

/**
 * @brief  更新 LED 显示
 * @details 将内存中的颜色数据转换并发送到 LED 灯带
 */
void ws2812_update(void)
{
    while (dma_transfer_complete == 0);

    dma_transfer_complete = 0;

    ws2812_update_buffer();

    DMA_Cmd(DMA1_Channel5, DISABLE);
    DMA_SetCurrDataCounter(DMA1_Channel5, WS2812_BUF_SIZE);
    DMA_Cmd(DMA1_Channel5, ENABLE);

    TIM_Cmd(WS2812_TIM, DISABLE);
    TIM_SetCounter(WS2812_TIM, 0);
    TIM_Cmd(WS2812_TIM, ENABLE);
}

/**
 * @brief  获取 LED 数量
 */
uint16_t ws2812_get_num_leds(void)
{
    return WS2812_NUM_LEDS;
}

/**
 * @brief  获取单个 LED 的 HSV 颜色
 */
void ws2812_get_hsv(uint16_t index, hsv_color_t *hsv)
{
    if (index >= WS2812_NUM_LEDS || hsv == NULL)
        return;

    *hsv = led_colors[index];
}

/**
 * @brief  获取 DMA 传输缓冲区指针
 */
uint16_t* ws2812_get_buffer(void)
{
    return ws2812_buffer;
}

/**
 * @brief  通知 DMA 传输完成
 */
void ws2812_notify_dma_complete(void)
{
    dma_transfer_complete = 1;
}

/**
 * @brief  单个 LED 亮度从零渐变到目标值
 */
void ws2812_led_brightness_fade_in(uint16_t index, hsv_color_t target_hsv,
                                   uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0) steps = 1;
    if (index >= WS2812_NUM_LEDS) return;

    target_hsv = ws2812_clamp_hsv(target_hsv);

    for (uint16_t step = 0; step <= steps; step++)
    {
        hsv_color_t cur;
        cur.hue = target_hsv.hue;
        cur.saturation = target_hsv.saturation;
        cur.value = (uint8_t)((uint32_t)target_hsv.value * step / steps);

        ws2812_set_hsv(index, cur);
        ws2812_update();

        if (delay_ms > 0)
            Delay_Ms(delay_ms);
    }
}

/**
 * @brief  渐变设置所有 LED 的颜色
 */
void ws2812_fade_to_color(hsv_color_t target_hsv, uint16_t steps, uint16_t delay_ms)
{
    if (steps == 0) steps = 1;

    target_hsv = ws2812_clamp_hsv(target_hsv);

    hsv_color_t start_colors[WS2812_NUM_LEDS];
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        start_colors[i] = led_colors[i];

    for (uint16_t step = 0; step <= steps; step++)
    {
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
        {
            hsv_color_t cur;
            cur.hue = start_colors[i].hue +
                (uint16_t)((int16_t)(target_hsv.hue - start_colors[i].hue) * step / steps);
            cur.saturation = start_colors[i].saturation +
                (uint8_t)((int16_t)(target_hsv.saturation - start_colors[i].saturation) * step / steps);
            cur.value = start_colors[i].value +
                (uint8_t)((int16_t)(target_hsv.value - start_colors[i].value) * step / steps);
            ws2812_set_hsv(i, cur);
        }
        ws2812_update();

        if (delay_ms > 0)
            Delay_Ms(delay_ms);
    }
}

/**
 * @brief  WS2812 电源开启时序
 */
void ws2812_power_on_sequence(void)
{
    ws2812_power_on();
    Delay_Ms(5);
}

/**
 * @brief  WS2812 电源关闭时序
 */
void ws2812_power_off_sequence(void)
{
    ws2812_effects_stop();
    ws2812_power_off();
}
