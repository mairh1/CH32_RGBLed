/**
 * @file led.c
 * @brief LED控制模块实现
 * @author Maiooo
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#include "led.h"

// 定义全局变量
MultiLedManager led_manager;
volatile uint32_t led_system_tick = 0;   // 10ms递增

/**
 * @brief LED硬件初始化（GPIO等）
 * @note 配置PA2-PA5为推挽输出，初始状态全部熄灭（高电平熄灭，低电平点亮）
 */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能GPIOA时钟
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);

    // 配置PA2-PA5为推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 初始状态：所有LED熄灭（高电平熄灭，低电平点亮）
    GPIO_ResetBits(GPIOA, GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5);
}

/**
 * @brief 硬件层设置LED状态
 * @param led_id LED编号 (0-3)
 * @param state true为点亮，false为熄灭
 */
void MultiLed_HW_SetState(LedId led_id, bool state)
{
    switch (led_id) {
        case LED_ID_1:
            if (state)
                GPIOA->BSHR = GPIO_Pin_2;  // SET -> 点亮
            else
                GPIOA->BCR = GPIO_Pin_2;   // RESET -> 熄灭
            break;

        case LED_ID_2:
            if (state)
                GPIOA->BSHR = GPIO_Pin_3;
            else
                GPIOA->BCR = GPIO_Pin_3;
            break;
        case LED_ID_3:
            if (state)
                GPIOA->BSHR = GPIO_Pin_4;
            else
                GPIOA->BCR = GPIO_Pin_4;
            break;
        case LED_ID_4:
            if (state)
                GPIOA->BSHR = GPIO_Pin_5;
            else
                GPIOA->BCR = GPIO_Pin_5;
            break;
        default:
            break;
    }
}

/**
 * @brief LED软件管理器初始化
 * @note 初始化所有LED为关闭状态，清除所有计数器和标志位
 */
void MultiLed_Init(void)
{
    LED_Init();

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
 * @note 需定期调用（建议每10ms一次），处理LED闪烁、定时关闭等逻辑
 */
void MultiLed_Process(void)
{
    uint32_t current_tick = led_system_tick;  // 获取当前10ms计数快照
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
                        MultiLed_HW_SetState((LedId)i, false);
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
                        MultiLed_HW_SetState((LedId)i, led->blink_state);

                        // 如果设置了目标闪烁次数，并且当前刚切换到亮状态，认为完成一次闪烁
                        if (led->blink_count_target > 0 && led->blink_state == true)
                        {
                            led->blink_count_current++;
                            if (led->blink_count_current >= led->blink_count_target)
                            {
                                // 达到目标次数，熄灭并切换为 OFF 状态
                                led->state = LED_STATE_OFF;
                                MultiLed_HW_SetState((LedId)i, false);
                                // 重置计数器以便下次复用
                                led->blink_count_target = 0;
                                led->blink_count_current = 0;
                            }
                        }
                    }
                }
                break;

            case LED_STATE_OFF:
            default:
                // 确保硬件关闭（防止残留状态）
                MultiLed_HW_SetState((LedId)i, false);
                break;
        }
    }
}

/**
 * @brief 点亮LED（保持常亮，直到调用MultiLed_Off或状态改变）
 * @param id LED编号 (0-3)
 */
void MultiLed_On(LedId id)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = led_system_tick;
    led->auto_off_enabled = false;
    MultiLed_HW_SetState(id, true);
}

/**
 * @brief 熄灭LED
 * @param id LED编号 (0-3)
 */
void MultiLed_Off(LedId id)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_OFF;
    MultiLed_HW_SetState(id, false);
}

/**
 * @brief 点亮LED并自动关闭
 * @param id LED编号 (0-3)
 * @param duration_ms 持续时间（毫秒）
 */
void MultiLed_OnFor(LedId id, uint32_t duration_ms)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_ON;
    led->on_timestamp = led_system_tick;
    led->auto_off_enabled = true;
    led->on_duration = duration_ms;
    MultiLed_HW_SetState(id, true);
}

/**
 * @brief 设置LED无限闪烁
 * @param id LED编号 (0-3)
 * @param period_ms 闪烁周期（毫秒），亮灭各占一半周期
 */
void MultiLed_Blink(LedId id, uint32_t period_ms)
{
    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = led_system_tick;
    led->blink_state = true;
    MultiLed_HW_SetState(id, true);
}

/**
 * @brief 设置LED闪烁指定次数后自动熄灭
 * @param id LED编号 (0-3)
 * @param period_ms 闪烁周期（毫秒），亮灭各占一半周期
 * @param times 闪烁次数（完成后自动熄灭）
 */
void MultiLed_BlinkTimes(LedId id, uint32_t period_ms, uint16_t times)
{
    if (times == 0) {
        // 次数为0等价于关闭
        MultiLed_Off(id);
        return;
    }

    LedHandle *led = &led_manager.leds[id];
    led->state = LED_STATE_BLINKING;
    led->blink_interval = period_ms;
    led->blink_toggle_ts = led_system_tick;
    led->blink_state = true;          // 初始为亮
    led->blink_count_target = times;
    led->blink_count_current = 0;      // 当前已完成0次
    MultiLed_HW_SetState(id, true);
}
