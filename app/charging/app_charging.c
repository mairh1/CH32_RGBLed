/**
 * @file    app_charging.c
 * @brief   应用层充电业务实现
 * @details 充电器插入/移除状态检测、FSM 事件分发、LED 充电显示编排、
 *          定时触发 ADC 电池采样。
 * @note    依赖：app_charging.h, app_state.h, app_fsm.h, app_led_display.h,
 *          charg.h, led.h, adc.h, config_power.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#include "app_charging.h"
#include "app_state.h"
#include "app_fsm.h"
#include "app_led_display.h"
#include "charg.h"
#include "led.h"
#include "adc.h"
#include "config_power.h"

/**
 * @brief  检查充电状态并处理相关事件
 */
void App_Charging_Check(void)
{
    if (CHARG_GetState() == SET)
    {
        /* 充电中：检测充电器移除 */
        if (CHARG_ReadPin() == SET)
        {
            CHARG_SetState(RESET);

            App_Fsm_Dispatch(EVENT_STOP);
            App_Fsm_SetState(STATE_IDLE);

            LED_Off(LED_ID_1);
            LED_Off(LED_ID_2);
            LED_Off(LED_ID_3);
            LED_Off(LED_ID_4);

            CHARG_SetTickCnt(0);

            App_LedDisplay_ChargingReset();

            g_system_bat_voltage = ADC_GetVoltage();

            if (g_system_bat_voltage < LOW_BATTERY_THRESHOLD_MV)
            {
                LED_BlinkTimes(LED_ID_1, LOW_BATTERY_BLINK_PERIOD_MS, LOW_BATTERY_BLINK_COUNT);
            }
            else
            {
                uint8_t count = App_LedDisplay_GetPowerLevel(g_system_bat_voltage);
                for (uint8_t i = 0; i < LED_COUNT; i++)
                {
                    if (i == count - 1)
                    {
                        LED_OnFor((LedId)i, POWER_DISPLAY_DURATION_MS);
                    }
                    else
                    {
                        LED_Off((LedId)i);
                    }
                }
            }

            return;
        }

        /* 充电中：周期采样电压 */
        if (CHARG_GetTickCnt() == CHARG_TICK_THRESHOLD)
        {
            CHARG_SetTickCnt(0);
            g_system_bat_voltage = ADC_GetVoltage();
        }

        App_LedDisplay_ChargingVoltage(g_system_bat_voltage);
    }
    else
    {
        /* 未充电：检测充电器插入 */
        if (CHARG_ReadPin() == RESET)
        {
            CHARG_SetState(SET);

            printf("charger inserted\r\n");

            App_Fsm_SetState(STATE_CHARG);
            App_Fsm_Dispatch(EVENT_START);
        }
    }
}
