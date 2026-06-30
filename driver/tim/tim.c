/**
 * @file    tim.c
 * @brief   定时器2 驱动实现
 * @details TIM2 作为系统 10ms 心跳定时器，中断内驱动按键扫描、LED 计数、
 *          充电采样、WS2812 特效 tick，并通过注册的回调通知应用层
 *          （如休眠计时）。
 * @note    依赖：tim.h, multi_button.h, led.h, charg.h, ws2812_effects.h。
 *          不依赖任何 app/ 层头文件（应用层 tick 通过回调注入）。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#include "tim.h"
#include "multi_button.h"
#include "led.h"
#include "charg.h"
#include "ws2812_effects.h"

/** @brief 应用层 tick 回调（由 app 注册，用于休眠计时等） */
static void (*s_app_tick_cb)(void) = NULL;

/**
 * @brief  注册应用层 10ms tick 回调
 * @param  cb  回调函数指针（由 app/app_power 注册）
 */
void tim_register_tick_callback(void (*cb)(void))
{
    s_app_tick_cb = cb;
}

/**
 * @brief  TIM2 中断服务函数
 * @details 响应 TIM2 更新中断，依次调用各模块 tick 与应用层回调。
 *          保持 ISR 短小，禁止在回调链中调用 printf/延时。
 */
void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        /* 按键去抖与事件检测（multi_button 中间件） */
        button_ticks();

        /* LED 状态机 tick */
        LED_TickIsr();

        /* 充电采样 tick */
        CHARG_TickIsr();

        /* WS2812 特效 tick */
        ws2812_effects_timer_isr();

        /* 应用层 tick（休眠计时等） */
        if (s_app_tick_cb != NULL)
        {
            s_app_tick_cb();
        }

        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}

/**
 * @brief  TIM2 定时器中断初始化
 * @param  arr  自动重装载值，决定定时周期
 * @param  psc  预分频系数，决定定时器时钟频率
 * @details 配置 TIM2 为向上计数模式，使能更新中断，设置 NVIC 优先级
 * @note   定时周期计算公式：T = (arr * psc) / TIM_CLK
 */
void tim2_int_init(uint16_t arr, uint16_t psc)
{
    NVIC_InitTypeDef nvic_init = {0};
    TIM_TimeBaseInitTypeDef tim_init = {0};

    RCC_PB1PeriphClockCmd(RCC_PB1Periph_TIM2, ENABLE);

    tim_init.TIM_Period = arr - 1;
    tim_init.TIM_Prescaler = psc - 1;
    tim_init.TIM_ClockDivision = TIM_CKD_DIV1;
    tim_init.TIM_CounterMode = TIM_CounterMode_Up;
    tim_init.TIM_RepetitionCounter = 1;
    TIM_TimeBaseInit(TIM2, &tim_init);

    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

    nvic_init.NVIC_IRQChannel = TIM2_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 0;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);

    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    TIM_Cmd(TIM2, ENABLE);
}
