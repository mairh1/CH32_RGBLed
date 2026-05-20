/**
 * @file ws2812_effects_config.c
 * @brief WS2812 特效参数配置源文件
 * @details 存放所有预置特效的常量定义及样式切换接口，
 *          集中管理特效参数以便于维护和扩展。
 *          新增特效时只需在此文件添加新的 const 定义、在 .h 中添加 extern 声明，
 *          并在 switch_WS2812_Style() 中增加 case 分支即可。
 * @author  Maiooo
 * @version 1.0
 * @date    2026-05-19
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#include "ws2812_effects_config.h"

/*============================================================================*/
/*                          全局变量定义                                        */
/*============================================================================*/

/** @brief 当前 WS2812 特效样式索引 */
uint8_t WS2812_style = 0;

/*============================================================================*/
/*                      预置特效参数定义                                       */
/*============================================================================*/

/** @brief 红色静态效果参数 */
const EffectParams_t static_style = {
    .type = EFFECT_STATIC,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .intensity = 128
};

/** @brief 呼吸灯效果参数 */
const EffectParams_t breathing = {
    .type = EFFECT_BREATHING,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .speed = 10,
    .steps = 100,
    .intensity = 200
};

/** @brief 追逐效果参数 */
const EffectParams_t chase = {
    .type = EFFECT_CHASE,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .speed = 10,
    .steps = 0,
    .intensity = 150
};

/** @brief 随机闪烁效果参数 */
const EffectParams_t random_blink = {
    .type = EFFECT_RANDOM_BLINK,
    .color = {.hue = 0, .saturation = 255, .value = 128},
    .speed = 100,
    .steps = 0,
    .intensity = 150
};

/** @brief 波浪特效参数 */
const EffectParams_t wave_params = {
    .type = EFFECT_WAVE,
    .color = {.hue = 0, .saturation = 255, .value = 128},
};

/** @brief 波浪式渐变点亮特效参数 */
const EffectParams_t wave_fadein = {
    .type = EFFECT_WAVE_FADEIN,
    .color = {.hue = 0, .saturation = 255, .value = 128},
};

/*============================================================================*/
/*                          WS2812 特效切换                                    */
/*============================================================================*/

void switch_WS2812_Style(uint8_t style)
{
    switch (style)
    {
        case 0:
            WS2812_Effects_Start(static_style);
            break;

        case 1:
            WS2812_Effects_Start(breathing);
            break;

        case 2:
            WS2812_Effects_Start(chase);
            break;

        case 3:
            WS2812_Effects_Start(random_blink);
            break;

        case 4:
            WS2812_Effects_Start(wave_params);
            break;

        case 5:
            WS2812_Effects_Start(wave_fadein);
            break;

        default:
            break;
    }
}
