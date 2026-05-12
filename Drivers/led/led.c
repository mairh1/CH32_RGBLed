/**
 * @file led.c
 * @brief LED业务逻辑层实现文件
 * @details 基于状态机实现LED多种显示模式管理，包括常亮、定时关闭、
 *          无限闪烁、指定次数闪烁等。本文件仅包含业务逻辑，
 *          硬件操作通过led_hal.h接口完成。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#include "led.h"

/** @brief LED管理器全局实例 */
MultiLedManager led_manager;

/** @brief 10ms系统时钟，需在定时器中断中递增 */
volatile uint32_t led_system_tick = 0;

/**
 * @brief LED软件管理器初始化
 * @details 按顺序完成：
 *          1. 调用HAL层初始化LED GPIO硬件
 *          2. 将所有LED重置为关闭状态
 *          3. 清除所有计数器和标志位
 */
void MultiLed_Init(void)
{
    LED_HAL_GPIO_Init();

    for (int i = 0; i < LED_COUNT; i++) {
        led_manager.leds[i].state = LED_STATE_OFF;
        led_manager.leds[i].auto_off_enabled = false;
        led_manager.leds[i].blink_state = false;
        led_manager.leds[i].blink_count_target = 0;
        led_manager.leds[i].blink_count_current = 0;
    }
}

/**
 * @brief LED状态机处理函数
 * @details 遍历所有LED句柄，根据当前状态执行对应逻辑：
 *          - LED_STATE_ON: 检查自动关闭延时是否到达
 *          - LED_STATE_BLINKING: 按半个周期切换亮灭，判断闪烁计数
 *          - LED_STATE_OFF: 确保硬件输出熄灭
 *
 * @note 需在10ms定时器中断或主循环中定期调用
 */
void MultiLed_Process(void)
{
    uint32_t current_tick = led_system_tick;
    LedHandle *led;

    for (int i = 0; i < LED_COUNT; i++)
    {
        led = &led_manager.leds[i];

        switch (led->state) {
            case LED_STATE_ON:
                if (led->auto_off_enabled)
                {
                    uint32_t elapsed_ms = (current_tick - led->on_timestamp) * 10;
                    if (elapsed_ms >= led->on_duration)
                    {
                        led->state = LED_STATE_OFF;
                        LED_HAL_SetState((LedId)i, false);
                    }
                }
                break;

            case LED_STATE_BLINKING:
                {
                    uint32_t half_period_ms = led->blink_interval / 2;
                    uint32_t elapsed_ms = (current_tick - led->blink_toggle_ts) * 10;
                    if (elapsed_ms >= half_period_ms)
                    {
                        led->blink_toggle_ts = current_tick;
                        led->blink_state = !led->blink_state;
                        LED_HAL_SetState((LedId)i, led->blink_state);

                        if (led->blink_count_target > 0 && led->blink_state == true)
                        {
                            led->blink_count_current++;
                            if (led->blink_count_current >= led->blink_count_target)
                            {
                                led->state = LED_STATE_OFF;
                                LED_HAL_SetState((LedId)i, false);
                                led->blink_count_target = 0;
                                led->blink_count_current = 0;
                            }
                        }
                    }
                }
                break;

            case LED_STATE_OFF:
            default:
                LED_HAL_SetState((LedId)i, false);
                break;
        }
    }
}

/**
 * @brief 点亮LED（常亮模式）
 * @details 设置LED为LED_STATE_ON状态，关闭自动关闭功能，
 *          通过HAL层接口点亮硬件。
 * @param id LED编号
 */
void MultiLed_On(LedId id)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = led_system_tick;
    led->auto_off_enabled = false;
    LED_HAL_SetState(id, true);
}

/**
 * @brief 熄灭LED
 * @details 设置LED为LED_STATE_OFF状态，通过HAL层接口熄灭硬件。
 * @param id LED编号
 */
void MultiLed_Off(LedId id)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_OFF;
    LED_HAL_SetState(id, false);
}

/**
 * @brief 点亮LED并在指定时间后自动关闭
 * @details 设置LED为LED_STATE_ON状态，使能自动关闭并记录
 *          持续时间，状态机处理函数将在超时后自动熄灭。
 * @param id LED编号
 * @param duration_ms 持续时间（毫秒）
 */
void MultiLed_OnFor(LedId id, uint32_t duration_ms)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = led_system_tick;
    led->auto_off_enabled = true;
    led->on_duration = duration_ms;
    LED_HAL_SetState(id, true);
}

/**
 * @brief 设置LED无限闪烁
 * @details 设置LED为LED_STATE_BLINKING状态，亮灭各占半个周期，
 *          持续闪烁直到调用MultiLed_Off或状态变更。
 * @param id LED编号
 * @param period_ms 闪烁周期（毫秒）
 */
void MultiLed_Blink(LedId id, uint32_t period_ms)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = led_system_tick;
    led->blink_state = true;
    LED_HAL_SetState(id, true);
}

/**
 * @brief 设置LED闪烁指定次数后自动熄灭
 * @details 设置LED为LED_STATE_BLINKING状态，完成指定次数的
 *          完整闪烁后自动切换为LED_STATE_OFF状态。
 *          当times为0时等价于直接熄灭。
 * @param id LED编号
 * @param period_ms 闪烁周期（毫秒）
 * @param times 闪烁次数（完成后自动熄灭）
 */
void MultiLed_BlinkTimes(LedId id, uint32_t period_ms, uint16_t times)
{
    if (times == 0) {
        MultiLed_Off(id);
        return;
    }

    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = led_system_tick;
    led->blink_state = true;
    led->blink_count_target = times;
    led->blink_count_current = 0;
    LED_HAL_SetState(id, true);
}
