/**
 * @file    app_init.c
 * @brief   应用层统一初始化与主循环入口实现
 * @details App_Init() 注册应用层回调并完成板级硬件初始化、FSM 初始化
 *          与上电自检；App_Run() 执行单轮主循环调度。
 * @note    依赖：app_init.h, app_fsm.h, app_power.h, app_key.h,
 *          app_charging.h, app_state.h, bsp_init.h, tim.h, pwr.h,
 *          charg_hal.h, config_feature.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#include "app_init.h"
#include "app_fsm.h"
#include "app_power.h"
#include "app_key.h"
#include "app_charging.h"
#include "app_state.h"
#include "bsp_init.h"
#include "tim.h"
#include "pwr.h"
#include "charg.h"
#include "led.h"
#include "ws2812_effects.h"
#include "config_feature.h"

/**
 * @brief  应用层初始化
 */
void App_Init(void)
{
    /* 注册应用层回调（须在 BSP_Init 启动 TIM2 前完成 tick 回调注册） */
    tim_register_tick_callback(App_Power_SleepTickIsr);
    CHARG_SetWakeCallback(App_Power_NotifyWake);
    PWR_SetKeyWakeCallback(App_Power_NotifyWake);

    /* 板级硬件初始化（NVIC、调试串口、TIM2、按键、充电、ADC、LED、WS2812） */
    BSP_Init();

    /* 系统状态机初始化 */
    App_Fsm_Init();

    /* 按键事件回调注册（multi_button attach） */
    App_Key_Init();

    /* 上电电池自检 */
    App_Power_SelfTest();
}

/**
 * @brief  应用层主循环单轮调度
 */
void App_Run(void)
{
    /* 休眠唤醒恢复 */
    App_Power_WakeCallback();

    /* 休眠进入判定 */
    App_Power_EnterStop();

    /* 按键事件轮询（消费 ISR 置位的事件标志） */
    App_Key_Poll();

    /* LED 状态机推进（定时关闭/闪烁） */
    LED_Process();

    /* 充电器插入/移除检测与充电显示 */
    App_Charging_Check();

    /* WS2812 特效非阻塞更新 */
    ws2812_effects_update();

    /* ACTIVE 状态电池周期检测 */
    App_Power_ActiveBatteryCheck();
}
