/**
 * @file    led_display.h
 * @brief   LED 电池电量显示模块
 * @details 基于 LED 指示灯实现电池电压等级的可视化反馈，
 *          支持普通电量显示和充电模式电量指示。
 * @author  Maiooo
 * @version 2.1
 * @date    2026-05-14
 */

#ifndef LED_DISPLAY_H
#define LED_DISPLAY_H

#include <stdint.h>
#include "led.h"

/**
 * @defgroup LED_DISPLAY  LED 电量显示模块
 * @{
 */

/** @brief 低电量阈值：低于此值触发低电量闪烁 */
#define LOW_BATTERY_THRESHOLD_MV    3300
/** @brief 1 颗 LED 上限阈值 */
#define VOLTAGE_LEVEL_1_MV          3500
/** @brief 2 颗 LED 上限阈值 */
#define VOLTAGE_LEVEL_2_MV          3800
/** @brief 3 颗 LED 上限阈值（4.1V 以上才亮第4颗，接近满充 4.2V） */
#define VOLTAGE_LEVEL_3_MV          4100

/** @brief 电量显示持续时间（ms） */
#define POWER_DISPLAY_DURATION_MS   5000
/** @brief 低电量闪烁周期（ms） */
#define LOW_BATTERY_BLINK_PERIOD_MS 2000
/** @brief 低电量闪烁次数 */
#define LOW_BATTERY_BLINK_COUNT     5

/**
 * @brief  根据电压值获取电量等级
 * @param  voltage_mv  电池电压值（mV）
 * @return 应点亮的 LED 数量，范围 1~4
 */
uint8_t led_get_power_level(uint16_t voltage_mv);

/**
 * @brief  显示系统当前电量
 * @param  value       电池电压值（mV）
 * @param  blink_delay 低电量闪烁周期（ms），0 则使用默认值
 */
void led_display_current_power(uint16_t value, uint32_t blink_delay);

/**
 * @brief  充电模式下显示电池当前电量
 * @param  value  电池电压值（mV）
 */
void led_display_charging_voltage(uint16_t value);

/**
 * @brief  重置充电显示的静态状态
 * @details 充电器断开时调用，确保下次插入充电器时显示能正确更新
 */
void led_display_charging_reset(void);

/** @} */

#endif /* LED_DISPLAY_H */
