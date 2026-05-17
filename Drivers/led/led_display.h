/**
 * @file    led_display.h
 * @brief   LED 电池电量显示模块
 * @details 基于 LED 指示灯实现电池电压等级的可视化反馈，
 *          支持普通电量显示和充电模式电量指示。
 *          通过 led.h 状态机接口实现非阻塞 LED 控制。
 * @author  Maiooo
 * @version 2.1
 * @date    2026-05-14
 *
 * Licensed under the terms of the WTFPL.
 */

#ifndef LED_DISPLAY_H
#define LED_DISPLAY_H

#include <stdint.h>
#include "led.h"

/**
 * @defgroup LED_DISPLAY  LED 电量显示模块
 * @{
 */

/**
 * @name 电压阈值（mV）
 * @{
 */
#define LOW_BATTERY_THRESHOLD_MV    3300    /**< 低电量阈值：低于此值触发低电量闪烁 */
#define VOLTAGE_LEVEL_1_MV          3500    /**< 1 颗 LED 上限阈值 */
#define VOLTAGE_LEVEL_2_MV          3800    /**< 2 颗 LED 上限阈值 */
#define VOLTAGE_LEVEL_3_MV          4000    /**< 3 颗 LED 上限阈值 */
/** @} */

/**
 * @name 显示参数
 * @{
 */
#define POWER_DISPLAY_DURATION_MS   5000    /**< 电量显示持续时间（ms） */
#define LOW_BATTERY_BLINK_PERIOD_MS 500     /**< 低电量闪烁周期（ms） */
#define LOW_BATTERY_BLINK_COUNT     5       /**< 低电量闪烁次数 */
/** @} */

/**
 * @brief 根据电压值获取电量等级（点亮 LED 数量）
 * @param voltage_mv  电池电压值（mV）
 * @return 应点亮的 LED 数量，范围 1~4
 * @note  返回值 1 时可能为低电量（<3300mV），需由调用方判断
 */
uint8_t led_get_power_level(uint16_t voltage_mv);

/**
 * @brief 显示系统当前电量
 * @details 根据电池电压值点亮对应数量的 LED：
 *          - < 3300mV: LED1 闪烁 5 次后进入休眠倒计时
 *          - 3300~3499mV: LED1 常亮 5 秒
 *          - 3500~3799mV: LED1+LED2 常亮 5 秒
 *          - 3800~3999mV: LED1+LED2+LED3 常亮 5 秒
 *          - >= 4000mV: LED1+LED2+LED3+LED4 常亮 5 秒
 * @note  非阻塞实现，依赖 MultiLed_Process() 驱动 LED 状态机
 * @param value  电池电压值（mV）
 */
void display_current_power(uint16_t value);

/**
 * @brief 充电模式下显示电池当前电量
 * @details 持续通过 LED 数量指示电量水平，自动关闭不需要的 LED：
 *          - < 3500mV: LED1 常亮
 *          - 3500~3799mV: LED1+LED2 常亮
 *          - 3800~3999mV: LED1+LED2+LED3 常亮
 *          - >= 4000mV: LED1+LED2+LED3+LED4 常亮
 * @param value  电池电压值（mV）
 */
void display_charging_battery_voltage(uint16_t value);

/** @} */

#endif /* LED_DISPLAY_H */
