/**
 * @file    key.c
 * @brief   按键业务逻辑层实现文件
 * @details 基于 multi_button 中间件实现按键事件检测，通过回调函数
 *          将按键事件分发至 FSM 状态机。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#include "key.h"

/** @brief 按键1 的 Button 实例 */
static Button btn1;

/**
 * @brief  按键1 单击事件回调
 * @param  btn  触发事件的按键对象指针
 */
static void btn1_single_click_handler(Button *btn)
{
    sleep_timer_cnt = 0;

    if (fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_SINGLE_CLICK);
    }
}

/**
 * @brief  按键1 双击事件回调
 * @param  btn  触发事件的按键对象指针
 */
static void btn1_double_click_handler(Button *btn)
{
    sleep_timer_cnt = 0;

    if (fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_DOUBLE_CLICK);
    }
}

/**
 * @brief  按键1 长按事件回调
 * @param  btn  触发事件的按键对象指针
 */
static void btn1_long_press_start_handler(Button *btn)
{
    sleep_timer_cnt = 0;

    if (fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_LONG_CLICK);
    }
}

/**
 * @brief  初始化按键模块
 * @details 初始化 GPIO 硬件、multi_button 按键对象并绑定事件回调
 */
void key_init(void)
{
    key_hal_gpio_init();

    button_init(&btn1, key_hal_read_level, Bit_RESET, KEY_1);

    button_attach(&btn1, BTN_SINGLE_CLICK, btn1_single_click_handler);
    button_attach(&btn1, BTN_DOUBLE_CLICK, btn1_double_click_handler);
    button_attach(&btn1, BTN_LONG_PRESS_START, btn1_long_press_start_handler);

    button_start(&btn1);
}
