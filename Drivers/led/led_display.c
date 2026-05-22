/**
 * @file    led_display.c
 * @brief   LED 电池电量显示模块实现
 * @details 实现通过 LED 指示灯直观反映电池电量等级的功能
 * @author  Maiooo
 * @version 2.1
 * @date    2026-05-14
 */

#include "led_display.h"
#include "pwr.h"

/**
 * @brief  根据电压值获取电量等级（点亮 LED 数量）
 * @param  voltage_mv  电池电压值（mV）
 * @return 应点亮的 LED 数量，范围 1~4
 */
uint8_t led_get_power_level(uint16_t voltage_mv)
{
    if (voltage_mv < VOLTAGE_LEVEL_1_MV)
        return 1;
    else if (voltage_mv < VOLTAGE_LEVEL_2_MV)
        return 2;
    else if (voltage_mv < VOLTAGE_LEVEL_3_MV)
        return 3;
    else
        return 4;
}

/**
 * @brief  设置 LED 显示数量
 * @param  count        点亮 LED 数量
 * @param  duration_ms  点亮时间（毫秒）
 */
static void led_set_display_count(uint8_t count, uint32_t duration_ms)
{
    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        if (i < count)
            multi_led_on_for((LedId)i, duration_ms);
        else
            multi_led_off((LedId)i);
    }
}

/**
 * @brief  显示系统当前电量
 * @param  value  电池电压值（mV）
 */
void led_display_current_power(uint16_t value)
{
    if (value < LOW_BATTERY_THRESHOLD_MV)
    {
        multi_led_blink_times(LED_ID_1, LOW_BATTERY_BLINK_PERIOD_MS, LOW_BATTERY_BLINK_COUNT);

        uint32_t blink_ticks = (uint32_t)LOW_BATTERY_BLINK_COUNT * LOW_BATTERY_BLINK_PERIOD_MS / 10;
        if (SLEEP_TIMER > blink_ticks + 50)
            sleep_timer_cnt = SLEEP_TIMER - blink_ticks - 50;
        else
            sleep_timer_cnt = SLEEP_TIMER;

        return;
    }

    uint8_t count = led_get_power_level(value);
    led_set_display_count(count, POWER_DISPLAY_DURATION_MS);
}

/**
 * @brief  充电模式下显示电池当前电量
 * @param  value  电池电压值（mV）
 */
void led_display_charging_voltage(uint16_t value)
{
    uint8_t count = led_get_power_level(value);

    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        if (i < count - 1)
            multi_led_on((LedId)i);
        else if (i == count - 1)
            multi_led_blink((LedId)i, LOW_BATTERY_BLINK_PERIOD_MS);
        else
            multi_led_off((LedId)i);
    }
}
