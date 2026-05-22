/**
 * @file    ws2812_effects_config.c
 * @brief   WS2812 特效参数配置源文件
 * @details 存放所有预置特效的常量定义及样式切换接口
 * @author  Maiooo
 * @version 1.0
 * @date    2026-05-19
 */

#include "ws2812_effects_config.h"

/** @brief 当前 WS2812 特效样式索引 */
uint8_t ws2812_style = 0;

/** @brief 用户自定义亮度 (0-255)，默认与预置参数保持一致 */
uint8_t ws2812_brightness = 128;

/** @brief 红色静态效果参数 */
const effect_params_t static_style = {
    .type = EFFECT_STATIC,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .intensity = 128
};

/** @brief 呼吸灯效果参数 */
const effect_params_t breathing = {
    .type = EFFECT_BREATHING,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .speed = 10,
    .steps = 100,
    .intensity = 200
};

/** @brief 追逐效果参数 */
const effect_params_t chase = {
    .type = EFFECT_CHASE,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .speed = 10,
    .steps = 0,
    .intensity = 150
};

/** @brief 随机闪烁效果参数 */
const effect_params_t random_blink = {
    .type = EFFECT_RANDOM_BLINK,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .speed = 100,
    .steps = 0,
    .intensity = 150
};

/** @brief 波浪特效参数 */
const effect_params_t wave_params = {
    .type = EFFECT_WAVE,
    .color = {.hue = 0, .saturation = 255, .value = 128},
};

/** @brief 波浪式渐变点亮特效参数 */
const effect_params_t wave_fadein = {
    .type = EFFECT_WAVE_FADEIN,
    .color = {.hue = 0, .saturation = 255, .value = 128},
};

/**
 * @brief  切换 WS2812 特效样式
 * @param  style  样式索引
 */
void ws2812_switch_style(uint8_t style)
{
    switch (style)
    {
        case 0:
            ws2812_effects_start(static_style);
            break;

        case 1:
            ws2812_effects_start(breathing);
            break;

        case 2:
            ws2812_effects_start(chase);
            break;

        case 3:
            ws2812_effects_start(random_blink);
            break;

        case 4:
            ws2812_effects_start(wave_params);
            break;

        case 5:
            ws2812_effects_start(wave_fadein);
            break;

        default:
            break;
    }
}
