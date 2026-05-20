/**
 * @file ws2812_effects_config.h
 * @brief WS2812 特效参数配置头文件
 * @details 定义所有预置特效的常量参数、特效样式管理与切换接口。
 *          新增特效时只需在此文件添加新的 extern 声明、在 .c 中定义，
 *          并在 switch_WS2812_Style() 中增加 case 分支即可。
 * @author  Maiooo
 * @version 1.0
 * @date    2026-05-19
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#ifndef WS2812_EFFECTS_CONFIG_H
#define WS2812_EFFECTS_CONFIG_H

#include "ws2812_effects.h"

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*                          配置宏定义                                         */
/*============================================================================*/

/**
 * @brief WS2812 特效样式总数
 * @note  必须与 switch_WS2812_Style() 中 case 分支数一致
 */
#define WS2812_STYLE_MAX        6

/*============================================================================*/
/*                      预置特效参数（外部链接）                                */
/*============================================================================*/

/** @brief 红色静态效果参数 */
extern const EffectParams_t static_style;

/** @brief 呼吸灯效果参数 */
extern const EffectParams_t breathing;

/** @brief 追逐效果参数 */
extern const EffectParams_t chase;

/** @brief 随机闪烁效果参数 */
extern const EffectParams_t random_blink;

/** @brief 波浪特效参数 */
extern const EffectParams_t wave_params;

/** @brief 波浪式渐变点亮特效参数 */
extern const EffectParams_t wave_fadein;

/*============================================================================*/
/*                          WS2812 控制接口                                    */
/*============================================================================*/

/**
 * @brief 当前 WS2812 特效样式索引
 * @details ACTIVE 状态下双击切换，值范围 0 ~ (WS2812_STYLE_MAX - 1)
 */
extern uint8_t WS2812_style;

/**
 * @brief  切换 WS2812 特效样式
 * @param  style  样式索引（0 ~ WS2812_STYLE_MAX - 1）
 * @note   样式映射关系：
 *         - 0: 红色静态
 *         - 1: 呼吸灯
 *         - 2: 追逐
 *         - 3: 随机闪烁
 *         - 4: 波浪
 *         - 5: 波浪式点亮
 * @see    WS2812_Effects_Start
 */
void switch_WS2812_Style(uint8_t style);

#ifdef __cplusplus
}
#endif

#endif /* WS2812_EFFECTS_CONFIG_H */
