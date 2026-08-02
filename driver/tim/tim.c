/**
 * @file    tim.c
 * @brief   TIM2 系统心跳驱动实现
 * @details TIM2 更新中断按 10ms 节拍驱动按键、指示灯、充电、WS2812 与
 *          已注册的应用层 tick 回调。中断处理仅执行非阻塞 tick 操作。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#include "tim.h"

#include <stddef.h>

#include "charg.h"
#include "led.h"
#include "multi_button.h"
#include "ws2812_effects.h"

/** @brief 应用层 tick 回调，由 app 层注册。 */
static void (*s_app_tick_callback)(void) = NULL;

/**
 * @brief  注册应用层 10ms tick 回调
 * @param  callback: 回调函数；传入 NULL 时取消注册
 */
void TIM2_RegisterTickCallback(void (*callback)(void))
{
    s_app_tick_callback = callback;
}

/**
 * @brief  TIM2 中断服务函数
 * @details 依次推进中间件、驱动与应用层的非阻塞 tick 回调。
 */
void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        button_ticks();
        LED_TickIsr();
        CHARG_TickIsr();
        ws2812_effects_timer_isr();

        if (s_app_tick_callback != NULL)
        {
            s_app_tick_callback();
        }

        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}

/**
 * @brief  配置 TIM2 更新中断但不启动计数器
 * @param  period: 自动重装载值，必须非零
 * @param  prescaler: 预分频值，必须非零
 */
void TIM2_Config(uint16_t period, uint16_t prescaler)
{
    NVIC_InitTypeDef nvic_init = {0};
    TIM_TimeBaseInitTypeDef tim_init = {0};

    if ((period == 0U) || (prescaler == 0U))
    {
        return;
    }

    RCC_PB1PeriphClockCmd(RCC_PB1Periph_TIM2, ENABLE);
    TIM_Cmd(TIM2, DISABLE);
    TIM_ITConfig(TIM2, TIM_IT_Update, DISABLE);

    tim_init.TIM_Period = period - 1U;
    tim_init.TIM_Prescaler = prescaler - 1U;
    tim_init.TIM_ClockDivision = TIM_CKD_DIV1;
    tim_init.TIM_CounterMode = TIM_CounterMode_Up;
    tim_init.TIM_RepetitionCounter = 1U;
    TIM_TimeBaseInit(TIM2, &tim_init);

    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

    nvic_init.NVIC_IRQChannel = TIM2_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0U;
    nvic_init.NVIC_IRQChannelSubPriority = 0U;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

/**
 * @brief  启动已配置的 TIM2 更新中断
 */
void TIM2_Start(void)
{
    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
    TIM_Cmd(TIM2, ENABLE);
}
