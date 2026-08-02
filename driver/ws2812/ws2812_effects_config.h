/**
 * @file    ws2812_effects_config.h
 * @brief   WS2812 特效参数配置头文件
 * @details 定义所有预置特效的常量参数、特效样式管理与切换接口
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef WS2812_EFFECTS_CONFIG_H
#define WS2812_EFFECTS_CONFIG_H

#include "ws2812_effects.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief WS2812 特效样式总数 */
#define WS2812_STYLE_MAX        6

/** @brief 橘金色静态效果参数 */
extern const effect_params_t static_style;

/** @brief 呼吸灯效果参数 */
extern const effect_params_t breathing;

/** @brief 随机闪烁效果参数 */
extern const effect_params_t random_blink;

/** @brief 心跳效果参数 */
extern const effect_params_t heartbeat;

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

/**
 * @brief  获取当前特效样式索引
 * @retval 样式索引（0 ~ WS2812_STYLE_MAX - 1）
 */
uint8_t ws2812_get_style(void);

/**
 * @brief  设置当前特效样式索引并切换
 * @param  style  样式索引（0 ~ WS2812_STYLE_MAX - 1）
 */
void ws2812_set_style(uint8_t style);

/**
 * @brief  循环切换到下一个特效样式
 * @details 在 0 ~ WS2812_STYLE_MAX-1 范围内循环递增
 */
void ws2812_cycle_next_style(void);

/**
 * @brief  获取用户自定义亮度
 * @retval 亮度值（0-255）
 */
uint8_t ws2812_get_brightness(void);

/**
 * @brief  设置用户自定义亮度
 * @param  brightness  亮度值（0-255）
 */
void ws2812_set_brightness(uint8_t brightness);

#ifdef __cplusplus
}
#endif

#endif /* WS2812_EFFECTS_CONFIG_H */
