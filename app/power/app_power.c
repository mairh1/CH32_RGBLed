/**
 * @file    app_power.c
 * @brief   应用层电源管理与电池策略实现
 * @details 休眠定时器、STOP 模式进入/唤醒编排、电池电压周期采样
 *          与低电保护策略。
 * @note    依赖：app_power.h, app_state.h, app_fsm.h, bsp_init.h,
 *          pwr.h, adc.h, key.h, charg.h, led.h, ws2812_effects.h,
 *          config_power.h, debug.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#include "app_power.h"
#include "app_state.h"
#include "app_fsm.h"
#include "app_led_display.h"
#include "bsp_init.h"
#include "pwr.h"
#include "adc.h"
#include "key.h"
#include "charg.h"
#include "led.h"
#include "ws2812_effects.h"
#include "config_power.h"
#include "config_feature.h"
#include "debug.h"
#include <stdio.h>

/* ═══════════════════════════════════════════════════
 *  共享状态定义
 * ═══════════════════════════════════════════════════ */
fsm_t g_app_fsm;                          /**< 系统主状态机实例 */
uint16_t g_system_bat_voltage;            /**< 系统电池电压（mV） */

volatile bool g_sleep_wake_flag;                   /**< 休眠唤醒标志位 */
volatile FunctionalState g_sleep_timer_switch;     /**< 休眠计时器开关 */
volatile uint32_t g_sleep_timer_cnt;      /**< 休眠计数值 */

/** @brief ACTIVE 电池检测上次采样 tick */
static uint32_t s_active_last_tick = 0;

/**
 * @brief  采样并更新系统电池电压
 */
static adc_status_t app_power_sample_voltage(void)
{
    return ADC_GetVoltageChecked(&g_system_bat_voltage);
}

/**
 * @brief  原子读取并清除 ISR 置位的唤醒标志
 */
static bool app_power_take_wake_flag(void)
{
    bool pending;

    /* 主循环上下文：使用 U-mode 可访问的 gintenr，避免访问 mstatus。 */
    __disable_irq();
    pending = g_sleep_wake_flag;
    g_sleep_wake_flag = false;
    __enable_irq();

    return pending;
}

/**
 * @brief  休眠定时器 10ms tick 回调
 * @details 由 TIM2 中断调用，休眠计时器开关使能时递增计数
 */
void App_Power_SleepTickIsr(void)
{
    if (g_sleep_timer_switch)
    {
        g_sleep_timer_cnt++;
    }
}

/**
 * @brief  置位休眠唤醒标志（由 pwr/charg 驱动唤醒回调调用）
 */
void App_Power_NotifyWake(void)
{
    g_sleep_wake_flag = true;
}

/**
 * @brief  上电电池自检
 */
void App_Power_SelfTest(void)
{
    for (uint8_t i = 0; i < LOW_BATTERY_SAMPLE_CNT; i++)
    {
        adc_status_t status = app_power_sample_voltage();

        if (status != ADC_STATUS_OK)
        {
            APP_LOG("ADC self-test failed: %d\n", (int)status);
            App_Fsm_SetState(STATE_ERROR);
            return;
        }
    }

    APP_LOG("SystemClk:%lu\r\n", (unsigned long)SystemCoreClock);
    APP_LOG("battery voltage --> %u mV\n", (unsigned int)g_system_bat_voltage);
}

/**
 * @brief  检测低压状态，电压不足则进入休眠等待
 */
app_power_check_status_t App_Power_CheckLowBatterySleep(void)
{
    adc_status_t status = app_power_sample_voltage();

    if (status != ADC_STATUS_OK)
    {
        APP_LOG("ADC sample failed: %d\n", (int)status);
        App_Fsm_SetState(STATE_ERROR);
        return APP_POWER_CHECK_ADC_ERROR;
    }

    if (g_system_bat_voltage < ADC_SHUTDOWN_VOLTAGE_MV)
    {
        g_sleep_timer_cnt = SLEEP_TIMER;
        g_sleep_timer_switch = ENABLE;
        return APP_POWER_CHECK_LOW_BATTERY;
    }
    return APP_POWER_CHECK_OK;
}

/**
 * @brief  ACTIVE 状态电池电压周期性检测
 */
void App_Power_ActiveBatteryCheck(void)
{
    uint32_t current_tick = LED_GetTick();
    adc_status_t status;

    if (App_Fsm_GetState() != STATE_ACTIVE)
    {
        s_active_last_tick = current_tick;
        return;
    }

    if ((current_tick - s_active_last_tick) < ACTIVE_BAT_CHECK_TICKS)
    {
        return;
    }

    s_active_last_tick = current_tick;

    status = app_power_sample_voltage();
    if (status != ADC_STATUS_OK)
    {
        APP_LOG("ADC sample failed: %d\n", (int)status);
        ws2812_power_off_sequence();
        App_Fsm_SetState(STATE_ERROR);
        return;
    }

    if (g_system_bat_voltage < ACTIVE_BAT_LOW_THRESHOLD_MV)
    {
        ws2812_power_off_sequence();
        App_Fsm_SetState(STATE_IDLE);

        g_sleep_timer_cnt = SLEEP_TIMER;
        g_sleep_timer_switch = ENABLE;
    }
}

/**
 * @brief  进入 STOP 休眠模式（应用层编排）
 */
void App_Power_EnterStop(void)
{
    app_state_t state = App_Fsm_GetState();

    if (state == STATE_IDLE)
    {
        g_sleep_timer_switch = ENABLE;
    }
    else
    {
        g_sleep_timer_switch = DISABLE;
        g_sleep_timer_cnt = 0;
    }

    if ((state == STATE_IDLE) &&
        ((KEY_ReadLevel(KEY_1) == 0U) || (CHARG_ReadPin() == RESET)))
    {
        /* 输入已处于活动电平，避免配置下降沿 EXTI 后漏掉已发生的边沿。 */
        g_sleep_timer_cnt = 0;
        return;
    }

    if (g_sleep_timer_cnt >= SLEEP_TIMER)
    {
        /* 关闭指示 LED */
        for (uint8_t i = 0; i < LED_COUNT; i++)
        {
            LED_Off((LedId)i);
        }

        /* 关闭 ADC 前端 */
        ADC_SetEnablePin(DISABLE);

        APP_LOG("enter stop mode\r\n");

        /* 执行 STOP 硬件序列（GPIO IPD、USBPD、EXTI 唤醒、WFI） */
        pwr_enter_stop_hw();

        /* WFI 返回后立即在线程上下文恢复时钟与外设。 */
        App_Power_WakeCallback();

        g_sleep_timer_cnt = 0;
        g_sleep_timer_switch = DISABLE;
    }
}

/**
 * @brief  休眠唤醒恢复（应用层编排）
 * @details 通过 BSP_RestoreAfterStop() 重新初始化 STOP 模式失效的外设并
 *          恢复系统心跳，不重新注册应用层回调。
 */
void App_Power_WakeCallback(void)
{
    bsp_status_t restore_status;

    if (app_power_take_wake_flag())
    {
        /* 重新初始化全部外设并恢复系统心跳。 */
        restore_status = BSP_RestoreAfterStop();

        /* 关闭 STOP 模式配置的 EXTI 唤醒中断，防止正常运行时误触发 */
        exti_key_int_deinit();
        charg_exti_int_deinit();

        if (restore_status != BSP_STATUS_OK)
        {
            App_Fsm_SetState(STATE_ERROR);
            return;
        }

        /* 读取一次电压，刷新 DMA 缓冲区 */
        if (app_power_sample_voltage() != ADC_STATUS_OK)
        {
            APP_LOG("ADC sample failed after wake\n");
            App_Fsm_SetState(STATE_ERROR);
            return;
        }

        /* 重置充电显示去抖状态，确保 LED 显示能立即恢复 */
        App_LedDisplay_ChargingReset();
    }
}
