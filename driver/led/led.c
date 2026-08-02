/**
 * @file    led.c
 * @brief   LED 驱动实现
 * @details 合并 HAL 层与状态机管理，基于 CH32L103 GPIO：
 *          - GPIO 初始化与硬件状态控制
 *          - 常亮、定时关闭、无限闪烁、指定次数闪烁
 * @note    依赖：led.h, _led_priv.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#include "led.h"
#include "_led_priv.h"

/* ═══════════════════════════════════════════════════
 *  私有数据
 * ═══════════════════════════════════════════════════ */

/** @brief LED GPIO 引脚表 */
static const uint16_t s_led_pin_table[LED_HW_COUNT] = {
    LED1_GPIO_PIN,
    LED2_GPIO_PIN,
    LED3_GPIO_PIN,
    LED4_GPIO_PIN
};

/** @brief LED 管理器私有实例 */
static multi_led_manager_t s_led_manager;

/** @brief 10ms 系统时钟，由 LED_TickIsr() 递增 */
static volatile uint32_t s_led_system_tick = 0;

/* ═══════════════════════════════════════════════════
 *  HAL 层
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化 LED 硬件（GPIO）
 * @details 使能 GPIOA 外设时钟，配置 PA2-PA5 为 50MHz 推挽输出模式
 */
void LED_GpioInit(void)
{
    GPIO_InitTypeDef gpio_init;

    RCC_PB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    gpio_init.GPIO_Pin = LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN | LED4_GPIO_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_Out_PP;

    GPIO_Init(LED_GPIO_GROUP, &gpio_init);

    GPIO_ResetBits(LED_GPIO_GROUP, LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN | LED4_GPIO_PIN);
}

/**
 * @brief  硬件层设置单个 LED 状态
 * @param  led_id  LED 编号
 * @param  state   true 为点亮，false 为熄灭
 */
void LED_SetHwState(LedId led_id, bool state)
{
    if (led_id >= LED_HW_COUNT) {
        return;
    }

    uint16_t pin = s_led_pin_table[led_id];

    if (state) {
        LED_GPIO_GROUP->BSHR = pin;
    } else {
        LED_GPIO_GROUP->BCR = pin;
    }
}

/* ═══════════════════════════════════════════════════
 *  LED 状态机管理
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  LED 软件管理器初始化
 * @details 初始化 LED 硬件并将所有 LED 重置为关闭状态
 */
void LED_Init(void)
{
    LED_GpioInit();

    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        s_led_manager.leds[i].state = LED_STATE_OFF;
        s_led_manager.leds[i].auto_off_enabled = false;
        s_led_manager.leds[i].blink_state = false;
        s_led_manager.leds[i].blink_count_target = 0;
        s_led_manager.leds[i].blink_count_current = 0;
    }
}

/**
 * @brief  LED 状态机处理函数
 * @details 遍历所有 LED 句柄，根据当前状态执行对应逻辑
 */
void LED_Process(void)
{
    uint32_t tick = s_led_system_tick;

    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        led_handle_t *led = &s_led_manager.leds[i];

        switch (led->state)
        {
            case LED_STATE_ON:
            {
                if (led->auto_off_enabled)
                {
                    uint32_t elapsed_ms = (tick - led->on_timestamp) * LED_TICK_MS;
                    if (elapsed_ms >= led->on_duration)
                    {
                        led->state = LED_STATE_OFF;
                        LED_SetHwState((LedId)i, false);
                    }
                }
                break;
            }

            case LED_STATE_BLINKING:
            {
                uint32_t half_period_ms = led->blink_interval / 2;
                uint32_t elapsed_ms = (tick - led->blink_toggle_ts) * LED_TICK_MS;
                if (elapsed_ms >= half_period_ms)
                {
                    led->blink_toggle_ts = tick;
                    led->blink_state = !led->blink_state;
                    LED_SetHwState((LedId)i, led->blink_state);

                    if ((led->blink_count_target > 0) && (led->blink_state == true))
                    {
                        led->blink_count_current++;
                        if (led->blink_count_current >= led->blink_count_target)
                        {
                            led->state = LED_STATE_OFF;
                            LED_SetHwState((LedId)i, false);
                            led->blink_count_target = 0;
                            led->blink_count_current = 0;
                        }
                    }
                }
                break;
            }

            case LED_STATE_OFF:
            default:
                LED_SetHwState((LedId)i, false);
                break;
        }
    }
}

/**
 * @brief  10ms 系统时钟中断回调
 * @details 由 TIM2 中断调用，递增内部 tick 计数
 */
void LED_TickIsr(void)
{
    s_led_system_tick++;
}

/**
 * @brief  获取当前 LED 系统 tick 值
 * @retval 10ms tick 计数
 */
uint32_t LED_GetTick(void)
{
    return s_led_system_tick;
}

/**
 * @brief  点亮 LED（常亮模式）
 * @param  id  LED 编号
 */
void LED_On(LedId id)
{
    if (id >= LED_COUNT)
    {
        return;
    }

    led_handle_t *led = &s_led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = s_led_system_tick;
    led->auto_off_enabled = false;
    LED_SetHwState(id, true);
}

/**
 * @brief  熄灭 LED
 * @param  id  LED 编号
 */
void LED_Off(LedId id)
{
    if (id >= LED_COUNT)
    {
        return;
    }

    led_handle_t *led = &s_led_manager.leds[id];
    led->state = LED_STATE_OFF;
    LED_SetHwState(id, false);
}

/**
 * @brief  点亮 LED 并在指定时间后自动关闭
 * @param  id           LED 编号
 * @param  duration_ms  持续时间（毫秒）
 */
void LED_OnFor(LedId id, uint32_t duration_ms)
{
    if (id >= LED_COUNT)
    {
        return;
    }

    led_handle_t *led = &s_led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = s_led_system_tick;
    led->auto_off_enabled = true;
    led->on_duration = duration_ms;
    LED_SetHwState(id, true);
}

/**
 * @brief  设置 LED 无限闪烁
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 */
void LED_Blink(LedId id, uint32_t period_ms)
{
    if (id >= LED_COUNT)
    {
        return;
    }

    led_handle_t *led = &s_led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = s_led_system_tick;
    led->blink_state = true;
    led->blink_count_target = 0;
    led->blink_count_current = 0;
    LED_SetHwState(id, true);
}

/**
 * @brief  设置 LED 闪烁指定次数后自动熄灭
 * @param  id         LED 编号
 * @param  period_ms  闪烁周期（毫秒）
 * @param  times      闪烁次数
 */
void LED_BlinkTimes(LedId id, uint32_t period_ms, uint16_t times)
{
    if ((id >= LED_COUNT) || (times == 0))
    {
        if (times == 0)
        {
            LED_Off(id);
        }
        return;
    }

    led_handle_t *led = &s_led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = s_led_system_tick;
    led->blink_state = true;
    led->blink_count_target = times;
    led->blink_count_current = 0;
    LED_SetHwState(id, true);
}
