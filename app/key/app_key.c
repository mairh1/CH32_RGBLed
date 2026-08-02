/**
 * @file    app_key.c
 * @brief   应用层按键事件路由实现
 * @details multi_button 回调运行在 TIM2 ISR 上下文，仅置位事件标志；
 *          App_Key_Poll() 在主循环中读取标志并分发到 FSM、打印日志。
 * @note    依赖：app_key.h, app_state.h, app_fsm.h, key.h, multi_button.h,
 *          config_feature.h, stdio.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#include "app_key.h"
#include "app_state.h"
#include "app_fsm.h"
#include "key.h"
#include "multi_button.h"
#include "config_feature.h"
#include <stdio.h>

/** @brief 待处理按键事件标志（ISR 置位，主循环消费） */
typedef enum {
    KEY_PENDING_NONE = 0,
    KEY_PENDING_SINGLE,
    KEY_PENDING_DOUBLE,
    KEY_PENDING_LONG
} key_pending_t;

static volatile key_pending_t s_pending = KEY_PENDING_NONE;

/**
 * @brief  按键单击回调（ISR 上下文，仅置位）
 */
static void app_key_single_handler(Button *btn)
{
    (void)btn;
    s_pending = KEY_PENDING_SINGLE;
}

/**
 * @brief  按键双击回调（ISR 上下文，仅置位）
 */
static void app_key_double_handler(Button *btn)
{
    (void)btn;
    s_pending = KEY_PENDING_DOUBLE;
}

/**
 * @brief  按键长按回调（ISR 上下文，仅置位）
 */
static void app_key_long_handler(Button *btn)
{
    (void)btn;
    s_pending = KEY_PENDING_LONG;
}

/**
 * @brief  初始化按键应用层
 */
void App_Key_Init(void)
{
    KEY_Init();

    KEY_Attach(BTN_SINGLE_CLICK, app_key_single_handler);
    KEY_Attach(BTN_DOUBLE_CLICK, app_key_double_handler);
    KEY_Attach(BTN_LONG_PRESS_START, app_key_long_handler);
}

/**
 * @brief  按键事件轮询（主循环调用）
 */
void App_Key_Poll(void)
{
    key_pending_t pending;

    /* 主循环上下文：使用 U-mode 可访问的 gintenr，避免访问 mstatus。 */
    __disable_irq();
    pending = s_pending;
    s_pending = KEY_PENDING_NONE;
    __enable_irq();

    if (pending == KEY_PENDING_NONE)
    {
        return;
    }

    /* 重置休眠计时器（任意按键活动） */
    g_sleep_timer_cnt = 0;

    /* 充电状态下忽略按键事件 */
    if (App_Fsm_GetState() == STATE_CHARG)
    {
        return;
    }

    switch (pending)
    {
        case KEY_PENDING_SINGLE:
            APP_LOG("btn1_single_click_handler\n");
            App_Fsm_Dispatch(EVENT_SINGLE_CLICK);
            break;

        case KEY_PENDING_DOUBLE:
            APP_LOG("btn1_double_click_handler\n");
            App_Fsm_Dispatch(EVENT_DOUBLE_CLICK);
            break;

        case KEY_PENDING_LONG:
            APP_LOG("btn1_long_press_start_handler\n");
            App_Fsm_Dispatch(EVENT_LONG_CLICK);
            break;

        default:
            break;
    }
}
