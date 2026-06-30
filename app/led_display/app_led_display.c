/**
 * @file    app_led_display.c
 * @brief   应用层 LED 电量显示策略实现
 * @details 电压→LED 映射、低电闪烁、充电模式电量指示。
 *          仅负责"显示"，不操纵休眠定时器。
 * @note    依赖：app_led_display.h, led.h, config_power.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#include "app_led_display.h"
#include "led.h"
#include "config_power.h"

/** @brief 充电显示去抖：上次电量等级 */
static uint8_t s_charging_last_count = 0;

/**
 * @brief  根据电压值获取电量等级（对应 LED 编号，1~4）
 */
uint8_t App_LedDisplay_GetPowerLevel(uint16_t voltage_mv)
{
    if (voltage_mv < VOLTAGE_LEVEL_1_MV)
    {
        return 1;
    }
    else if (voltage_mv < VOLTAGE_LEVEL_2_MV)
    {
        return 2;
    }
    else if (voltage_mv < VOLTAGE_LEVEL_3_MV)
    {
        return 3;
    }
    else
    {
        return 4;
    }
}

/**
 * @brief  点亮对应等级的单个 LED
 * @param  count        电量等级（1~4，对应 LED1~LED4）
 * @param  duration_ms  点亮时间（毫秒）
 */
static void app_led_set_display_count(uint8_t count, uint32_t duration_ms)
{
    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        if (i == count - 1)
        {
            LED_OnFor((LedId)i, duration_ms);
        }
        else
        {
            LED_Off((LedId)i);
        }
    }
}

/**
 * @brief  显示系统当前电量
 * @note   低电量时闪烁 LED1（红）指定次数；正常时按电量等级点亮对应颜色 LED
 */
void App_LedDisplay_CurrentPower(uint16_t value, uint32_t blink_delay)
{
    uint32_t period = blink_delay ? blink_delay : LOW_BATTERY_BLINK_PERIOD_MS;

    if (value < LOW_BATTERY_THRESHOLD_MV)
    {
        LED_BlinkTimes(LED_ID_1, period, LOW_BATTERY_BLINK_COUNT);
        return;
    }

    uint8_t count = App_LedDisplay_GetPowerLevel(value);
    app_led_set_display_count(count, POWER_DISPLAY_DURATION_MS);
}

/**
 * @brief  重置充电显示的静态状态
 */
void App_LedDisplay_ChargingReset(void)
{
    s_charging_last_count = 0;
}

/**
 * @brief  显示充电模式下的电池当前电量
 * @note   满电（≥4.1V）时 LED4（绿）常亮；否则仅当前等级对应颜色 LED 闪烁。
 *         等级未变化时跳过刷新。
 */
void App_LedDisplay_ChargingVoltage(uint16_t value)
{
    uint8_t count = App_LedDisplay_GetPowerLevel(value);

    if (count == s_charging_last_count)
    {
        return;
    }

    s_charging_last_count = count;

    if (value >= VOLTAGE_LEVEL_4_MV)
    {
        /* 满电：仅 LED4（绿）常亮 */
        for (uint8_t i = 0; i < LED_COUNT; i++)
        {
            if (i == LED_ID_4)
            {
                LED_On((LedId)i);
            }
            else
            {
                LED_Off((LedId)i);
            }
        }
        return;
    }

    /* 充电中：仅当前等级 LED 闪烁，其余熄灭 */
    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        if (i == count - 1)
        {
            LED_Blink((LedId)i, LOW_BATTERY_BLINK_PERIOD_MS);
        }
        else
        {
            LED_Off((LedId)i);
        }
    }
}
