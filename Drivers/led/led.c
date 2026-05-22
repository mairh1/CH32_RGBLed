/**
 * @file    led.c
 * @brief   LED 业务逻辑层实现文件
 * @details 基于状态机实现 LED 多种显示模式管理，包括常亮、定时关闭、
 *          无限闪烁、指定次数闪烁等。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#include "led.h"

/** @brief LED 管理器全局实例 */
multi_led_manager_t led_manager;

/** @brief 10ms 系统时钟，需在定时器中断中递增 */
volatile uint32_t led_system_tick = 0;

/**
 * @brief  LED 软件管理器初始化
 * @details 初始化 LED 硬件并将所有 LED 重置为关闭状态
 */
void multi_led_init(void)
{
    led_hal_gpio_init();

    for (int i = 0; i < LED_COUNT; i++) {
        led_manager.leds[i].state = LED_STATE_OFF;
        led_manager.leds[i].auto_off_enabled = false;
        led_manager.leds[i].blink_state = false;
        led_manager.leds[i].blink_count_target = 0;
        led_manager.leds[i].blink_count_current = 0;
    }
}

/**
 * @brief  LED 状态机处理函数
 * @details 遍历所有 LED 句柄，根据当前状态执行对应逻辑
 */
void multi_led_process(void)
{
    uint32_t tick = led_system_tick;
    led_handle_t *led;

    for (int i = 0; i < LED_COUNT; i++)
    {
        led = &led_manager.leds[i];

        switch (led->state) {
            case LED_STATE_ON:
                if (led->auto_off_enabled)
                {
                    uint32_t elapsed_ms = (tick - led->on_timestamp) * 10;
                    if (elapsed_ms >= led->on_duration)
                    {
                        led->state = LED_STATE_OFF;
                        led_hal_set_state((LedId)i, false);
                    }
                }
                break;

            case LED_STATE_BLINKING:
                {
                    uint32_t half_period_ms = led->blink_interval / 2;
                    uint32_t elapsed_ms = (tick - led->blink_toggle_ts) * 10;
                    if (elapsed_ms >= half_period_ms)
                    {
                        led->blink_toggle_ts = tick;
                        led->blink_state = !led->blink_state;
                        led_hal_set_state((LedId)i, led->blink_state);

                        if (led->blink_count_target > 0 && led->blink_state == true)
                        {
                            led->blink_count_current++;
                            if (led->blink_count_current >= led->blink_count_target)
                            {
                                led->state = LED_STATE_OFF;
                                led_hal_set_state((LedId)i, false);
                                led->blink_count_target = 0;
                                led->blink_count_current = 0;
                            }
                        }
                    }
                }
                break;

            case LED_STATE_OFF:
            default:
                led_hal_set_state((LedId)i, false);
                break;
        }
    }
}

/**
 * @brief  点亮 LED（常亮模式）
 * @param  id  LED 编号
 */
void multi_led_on(LedId id)
{
    led_handle_t *led = &led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = led_system_tick;
    led->auto_off_enabled = false;
    led_hal_set_state(id, true);
}

/**
 * @brief  熄灭 LED
 * @param  id  LED 编号
 */
void multi_led_off(LedId id)
{
    led_handle_t *led = &led_manager.leds[id];
    led->state = LED_STATE_OFF;
    led_hal_set_state(id, false);
}

/**
 * @brief  点亮 LED 并在指定时间后自动关闭
 * @param  id           LED 编号
 * @param  duration_ms  持续时间（毫秒）
 */
void multi_led_on_for(LedId id, uint32_t duration_ms)
{
    led_handle_t *led = &led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = led_system_tick;
    led->auto_off_enabled = true;
    led->on_duration = duration_ms;
    led_hal_set_state(id, true);
}

/**
 * @brief  设置 LED 无限闪烁
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 */
void multi_led_blink(LedId id, uint32_t period_ms)
{
    led_handle_t *led = &led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = led_system_tick;
    led->blink_state = true;
    led_hal_set_state(id, true);
}

/**
 * @brief  设置 LED 闪烁指定次数后自动熄灭
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 * @param  times      闪烁次数
 */
void multi_led_blink_times(LedId id, uint32_t period_ms, uint16_t times)
{
    if (times == 0) {
        multi_led_off(id);
        return;
    }

    led_handle_t *led = &led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = led_system_tick;
    led->blink_state = true;
    led->blink_count_target = times;
    led->blink_count_current = 0;
    led_hal_set_state(id, true);
}
