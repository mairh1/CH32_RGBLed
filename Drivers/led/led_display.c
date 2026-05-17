/**
 * @file    led_display.c
 * @brief   LED 电池电量显示模块实现
 * @details 实现通过 LED 指示灯直观反映电池电量等级的功能，
 *          包含普通电量显示和充电模式下的电量指示。
 *          依赖 led.h 控制硬件指示灯，依赖 pwr.h 管理休眠逻辑。
 *          所有 LED 操作均为非阻塞，由 MultiLed_Process() 驱动状态机。
 * @author  Maiooo
 * @version 2.1
 * @date    2026-05-14
 *
 * Licensed under the terms of the WTFPL.
 */

#include "led_display.h"
#include "pwr.h"

/**
 * @brief 根据电压值获取电量等级（点亮 LED 数量）
 * @param voltage_mv  电池电压值（mV）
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
 * @brief 设置 LED 显示数量（点亮 LED 数量）
 * @param count  点亮 LED 数量
 * @param duration_ms  点亮时间（毫秒）
 */
static void led_set_display_count(uint8_t count, uint32_t duration_ms)
{
    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        if (i < count)
            MultiLed_OnFor((LedId)i, duration_ms);
        else
            MultiLed_Off((LedId)i);
    }
}

/**
 * @brief 显示系统当前电量
 * @param value  电池电压值（mV）
 */
void display_current_power(uint16_t value)
{
    if (value < LOW_BATTERY_THRESHOLD_MV)
    {
        MultiLed_BlinkTimes(LED_ID_1, LOW_BATTERY_BLINK_PERIOD_MS, LOW_BATTERY_BLINK_COUNT);

        uint32_t blink_ticks = (uint32_t)LOW_BATTERY_BLINK_COUNT * LOW_BATTERY_BLINK_PERIOD_MS / 10;
        if (SLEEP_TIMER > blink_ticks + 50)
            SleepTimerCnt = SLEEP_TIMER - blink_ticks - 50;
        else
            SleepTimerCnt = SLEEP_TIMER;

        return;
    }

    uint8_t count = led_get_power_level(value);
    led_set_display_count(count, POWER_DISPLAY_DURATION_MS);
}

/**
 * @brief 充电模式下显示电池当前电量
 * @param value  电池电压值（mV）
 */
void display_charging_battery_voltage(uint16_t value)
{
    uint8_t count = led_get_power_level(value);

    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        if (i < count)
            MultiLed_On((LedId)i);
        else
            MultiLed_Off((LedId)i);
    }
}
