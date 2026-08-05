/**
 * @file    app_init.c
 * @brief   应用层统一初始化与主循环入口实现
 * @details App_Init() 注册应用层回调、初始化 FSM 与按键事件，并完成上电
 *          自检；板级硬件初始化由 User/main.c 调度。
 * @note    依赖：app_init.h, app_fsm.h, app_power.h, app_key.h,
 *          app_charging.h, app_state.h, tim.h, pwr.h,
 *          charg.h, config_feature.h。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#include "app_init.h"
#include "app_fsm.h"
#include "app_power.h"
#include "app_key.h"
#include "app_charging.h"
#include "app_state.h"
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
    /* BSP_Start() 启动 TIM2 前完成回调注册。 */
    TIM2_RegisterTickCallback(App_Power_SleepTickIsr);
    CHARG_SetWakeCallback(App_Power_NotifyWake);
    PWR_SetKeyWakeCallback(App_Power_NotifyWake);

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

    /* 按键事件轮询（消费 ISR 置位的事件标志） */
    App_Key_Poll();

    /* LED 状态机推进（定时关闭/闪烁） */
    LED_Process();

    /* 充电器插入/移除检测与充电显示 */
    App_Charging_Check();

    /* 休眠进入判定：所有输入处理完成后再决定是否进入 STOP */
    App_Power_EnterStop();

    /* WS2812 特效非阻塞更新 */
    if (ws2812_effects_update() != WS2812_STATUS_OK)
    {
        App_Fsm_SetState(STATE_ERROR);
    }

    /* ACTIVE 状态电池周期检测 */
    App_Power_ActiveBatteryCheck();
}
