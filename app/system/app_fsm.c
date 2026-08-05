/**
 * @file    app_fsm.c
 * @brief   应用层系统状态机实现
 * @details 系统状态处理函数：IDLE/ACTIVE/CHARG/ERROR。
 *          按键事件驱动状态切换，并编排 WS2812/LED/ADC 行为。
 * @note    依赖：app_fsm.h, app_power.h, app_led_display.h, app_state.h,
 *          ws2812.h, ws2812_effects.h, ws2812_effects_config.h, led.h, charg.h,
 *          pwr.h, adc.h, config_power.h, config_feature.h。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#include "app_fsm.h"
#include "app_power.h"
#include "app_led_display.h"
#include "app_state.h"
#include "ws2812.h"
#include "ws2812_effects.h"
#include "ws2812_effects_config.h"
#include "led.h"
#include "charg.h"
#include "pwr.h"
#include "adc.h"
#include "config_power.h"
#include "config_feature.h"
#include <stdio.h>

/** @brief 单击亮度增量 */
#define BRIGHTNESS_STEP      26

/** @brief FSM 状态处理函数表 */
static const fsm_state_handler_t s_state_table[STATE_COUNT] = {
    [STATE_IDLE]   = App_Fsm_StateIdle,
    [STATE_ACTIVE] = App_Fsm_StateActive,
    [STATE_CHARG]  = App_Fsm_StateCharg,
    [STATE_ERROR]  = App_Fsm_StateError
};

/**
 * @brief  初始化系统状态机
 */
void App_Fsm_Init(void)
{
    fsm_status_t status = fsm_init(&g_app_fsm, STATE_IDLE, s_state_table, STATE_COUNT, NULL);

    if (status != FSM_OK)
    {
        APP_LOG("FSM init failed: %d\n", status);
        while (1)
        {
            /* 初始化失败，死循环 */
        }
    }
}

/**
 * @brief  分发事件到系统状态机
 */
void App_Fsm_Dispatch(uint8_t event)
{
    (void)fsm_dispatch_event(&g_app_fsm, event);
}

/**
 * @brief  获取当前系统状态
 */
app_state_t App_Fsm_GetState(void)
{
    return (app_state_t)fsm_get_state(&g_app_fsm);
}

/**
 * @brief  强制设置系统状态
 */
void App_Fsm_SetState(app_state_t state)
{
    (void)fsm_set_state(&g_app_fsm, (uint8_t)state);
}

/**
 * @brief  空闲状态处理函数
 * @note   单击显示电量，双击检测低电量后休眠，长按启动 WS2812
 */
void App_Fsm_StateIdle(fsm_t *fsm, uint8_t event)
{
    (void)fsm;
    g_sleep_timer_cnt = 0;

    switch (event)
    {
        case EVENT_SINGLE_CLICK:
        {
            adc_status_t status;
            uint16_t voltage;

            APP_LOG("[IDLE] Button : Single Click\n");

            status = ADC_GetVoltageChecked(&voltage);
            if (status != ADC_STATUS_OK)
            {
                APP_LOG("ADC sample failed: %d\n", (int)status);
                App_Fsm_SetState(STATE_ERROR);
                break;
            }

            APP_LOG("bat_voltage -> %d\n", voltage);

            App_LedDisplay_CurrentPower(voltage, LOW_BATTERY_BLINK_PERIOD_MS);
            break;
        }

        case EVENT_DOUBLE_CLICK:
        {
            APP_LOG("[IDLE] Button : Double Click\n");

            if (App_Power_CheckLowBatterySleep() != APP_POWER_CHECK_OK)
            {
                break;
            }
            break;
        }

        case EVENT_LONG_CLICK:
        {
            APP_LOG("[IDLE] Button : Long Click\n");

            /* 极低电量（<1.0V）：直接强制休眠 */
            if (App_Power_CheckLowBatterySleep() != APP_POWER_CHECK_OK)
            {
                break;
            }

            /* 进入 ACTIVE 前二次确认：电压必须 ≥ 3.3V
             * CheckLowBatterySleep() 内部已采样并更新 g_system_bat_voltage，
             * 此处复用该值，无需重复 ADC 读取 */
            if (g_system_bat_voltage < ACTIVE_BAT_LOW_THRESHOLD_MV)
            {
                APP_LOG("[IDLE] Battery %dmV < %dmV, refuse ACTIVE\n",
                        g_system_bat_voltage, ACTIVE_BAT_LOW_THRESHOLD_MV);
                App_LedDisplay_CurrentPower(g_system_bat_voltage,
                                            LOW_BATTERY_BLINK_PERIOD_MS);
                break;
            }

            ws2812_power_on_sequence();
            App_Fsm_SetState(STATE_ACTIVE);
            ws2812_switch_style(ws2812_get_style());
            break;
        }

        default:
            APP_LOG("[IDLE] Ignore the event: %d\n", event);
            break;
    }
}

/**
 * @brief  工作状态处理函数
 * @note   单击调亮度，双击切换特效，长按关闭 WS2812 返回空闲
 */
void App_Fsm_StateActive(fsm_t *fsm, uint8_t event)
{
    (void)fsm;
    g_sleep_timer_cnt = 0;

    switch (event)
    {
        case EVENT_SINGLE_CLICK:
        {
            APP_LOG("[ACTIVE] Button : Single Click\n");
            ws2812_effects_adjust_brightness(BRIGHTNESS_STEP);
            break;
        }

        case EVENT_DOUBLE_CLICK:
        {
            APP_LOG("[ACTIVE] Button : Double Click\n");
            ws2812_cycle_next_style();
            break;
        }

        case EVENT_LONG_CLICK:
            ws2812_power_off_sequence();
            App_Fsm_SetState(STATE_IDLE);
            break;

        default:
            APP_LOG("[ACTIVE] Ignore the event: %d\n", event);
            break;
    }
}

/**
 * @brief  充电状态处理函数
 * @note   EVENT_START 禁用休眠和 WS2812、开启 ADC 周期采样；
 *         EVENT_STOP 恢复休眠、关闭 LED
 */
void App_Fsm_StateCharg(fsm_t *fsm, uint8_t event)
{
    (void)fsm;
    switch (event)
    {
        case EVENT_START:
            g_sleep_timer_switch = DISABLE;
            g_sleep_timer_cnt = 0;

            ws2812_power_off_sequence();

            CHARG_SetTickFlag(SET);
            break;

        case EVENT_STOP:
            g_sleep_timer_switch = ENABLE;
            g_sleep_timer_cnt = 0;

            CHARG_SetTickFlag(RESET);
            CHARG_SetTickCnt(0);

            LED_Off(LED_ID_1);
            LED_Off(LED_ID_2);
            LED_Off(LED_ID_3);
            LED_Off(LED_ID_4);
            break;

        default:
            break;
    }
}

/**
 * @brief  错误状态处理函数
 */
void App_Fsm_StateError(fsm_t *fsm, uint8_t event)
{
    (void)event;
    /* 错误状态忽略所有事件 */
}
