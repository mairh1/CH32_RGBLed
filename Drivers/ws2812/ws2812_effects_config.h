/**
 * @file    ws2812_effects_config.h
 * @brief   WS2812 特效参数配置头文件
 * @details 定义所有预置特效的常量参数、特效样式管理与切换接口
 * @author  Maiooo
 * @version 1.0
 * @date    2026-05-19
 */

#ifndef WS2812_EFFECTS_CONFIG_H
#define WS2812_EFFECTS_CONFIG_H

#include "ws2812_effects.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief WS2812 特效样式总数 */
#define WS2812_STYLE_MAX        6

/** @brief 红色静态效果参数 */
extern const effect_params_t static_style;

/** @brief 呼吸灯效果参数 */
extern const effect_params_t breathing;

/** @brief 追逐效果参数 */
extern const effect_params_t chase;

/** @brief 随机闪烁效果参数 */
extern const effect_params_t random_blink;

/** @brief 波浪特效参数 */
extern const effect_params_t wave_params;

/** @brief 波浪式渐变点亮特效参数 */
extern const effect_params_t wave_fadein;

/** @brief 当前 WS2812 特效样式索引 */
extern uint8_t ws2812_style;

/** @brief 用户自定义亮度 (0-255)，关闭再打开后仍保留 */
extern uint8_t ws2812_brightness;

/**
 * @brief  切换 WS2812 特效样式
 * @param  style  样式索引（0 ~ WS2812_STYLE_MAX - 1）
 */
void ws2812_switch_style(uint8_t style);

#ifdef __cplusplus
}
#endif

#endif /* WS2812_EFFECTS_CONFIG_H */
