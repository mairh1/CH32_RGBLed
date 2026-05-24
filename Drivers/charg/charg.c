/**
 * @file    charg.c
 * @brief   充电检测业务逻辑层实现
 * @details 实现基于充电检测 HAL 层的上层业务逻辑，包括：
 *          - 充电器插入/移除状态检测
 *          - FSM 状态机事件分发（充电开始/停止）
 *          - LED 指示灯控制
 *          - 定时触发 ADC 电池电压采样
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#include "charg.h"
#include "main.h"
#include "led_display.h"

/** @brief 充电检测全局实例 */
charg_t charg = {RESET, RESET, 0};

/**
 * @brief  检查充电状态并处理相关事件
 * @details 每个主循环周期调用一次
 */
void charg_check_state(void)
{
    if (charg.state == SET)
    {
        if (charg_gpio_read_pin() == SET)
        {
            charg.state = RESET;

            fsm_dispatch_event(&my_fsm, EVENT_STOP);

            fsm_set_state(&my_fsm, STATE_IDLE);

            multi_led_off(LED_ID_1);
            multi_led_off(LED_ID_2);
            multi_led_off(LED_ID_3);
            multi_led_off(LED_ID_4);

            charg.tick_cnt = 0;

            led_display_charging_reset();

            system_bat_voltage = adc_get_voltage();

            if (system_bat_voltage < LOW_BATTERY_THRESHOLD_MV)
            {
                multi_led_blink_times(LED_ID_1, 500, LOW_BATTERY_BLINK_COUNT);
            }
            else
            {
                uint8_t count = led_get_power_level(system_bat_voltage);
                for (uint8_t i = 0; i < LED_COUNT; i++)
                {
                    if (i < count)
                        multi_led_on_for((LedId)i, POWER_DISPLAY_DURATION_MS);
                    else
                        multi_led_off((LedId)i);
                }
            }

            return;
        }

        if (charg.tick_cnt == CHARG_TICK_THRESHOLD)
        {
            charg.tick_cnt = 0;

            system_bat_voltage = adc_get_voltage();
        }

        led_display_charging_voltage(system_bat_voltage);
    }
    else
    {
        if (charg_gpio_read_pin() == RESET)
        {
            charg.state = SET;

            fsm_set_state(&my_fsm, STATE_CHARG);

            fsm_dispatch_event(&my_fsm, EVENT_START);
        }
    }
}
