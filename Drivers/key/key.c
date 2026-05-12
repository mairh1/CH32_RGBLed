/**
 * @file key.c
 * @brief 按键业务逻辑层实现文件
 * @details 基于multi_button中间件实现按键事件检测，通过回调函数
 *          将按键事件分发至FSM状态机。本文件仅包含业务逻辑，
 *          硬件操作通过key_hal.h接口完成。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#include "key.h"

/** @brief 按键1的Button实例 */
static Button btn1;

/**
 * @brief 按键1单击事件回调
 * @details 清零休眠计时器，若当前不处于充电状态则向FSM发送单击事件。
 *
 * @param btn 触发事件的按键对象指针
 */
static void btn1_single_click_handler(Button *btn)
{
    SLEEP_TIMER_CNT = 0;

    if (fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_SINGLE_CLICK);
    }
}

/**
 * @brief 按键1双击事件回调
 * @details 清零休眠计时器，若当前不处于充电状态则向FSM发送双击事件。
 *
 * @param btn 触发事件的按键对象指针
 */
static void btn1_double_click_handler(Button *btn)
{
    SLEEP_TIMER_CNT = 0;

    if (fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_DOUBLE_CLICK);
    }
}

/**
 * @brief 按键1长按事件回调
 * @details 清零休眠计时器，若当前不处于充电状态则向FSM发送长按事件。
 *
 * @param btn 触发事件的按键对象指针
 */
static void btn1_long_press_start_handler(Button *btn)
{
    SLEEP_TIMER_CNT = 0;

    if (fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_LONG_CLICK);
    }
}

/**
 * @brief 初始化按键模块
 * @details 按顺序完成：
 *          1. 调用HAL层初始化GPIO硬件
 *          2. 使用multi_button库初始化按键对象
 *          3. 绑定单击、双击、长按三种事件回调
 *          4. 启动按键检测
 */
void Key_Init(void)
{
    KEY_HAL_GPIO_Init();

    button_init(&btn1, KEY_HAL_ReadLevel, Bit_RESET, Key_1);

    button_attach(&btn1, BTN_SINGLE_CLICK, btn1_single_click_handler);
    button_attach(&btn1, BTN_DOUBLE_CLICK, btn1_double_click_handler);
    button_attach(&btn1, BTN_LONG_PRESS_START, btn1_long_press_start_handler);

    button_start(&btn1);
}
