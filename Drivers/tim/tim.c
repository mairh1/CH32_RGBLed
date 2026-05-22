/**
 * @file    tim.c
 * @brief   定时器2中断服务程序及初始化函数
 * @details 包含 TIM2 中断处理函数和初始化配置，用于系统定时扫描、
 *          LED 更新、充电采样及休眠计时
 */

#include "tim.h"

/**
 * @brief  TIM2 中断服务函数
 * @details 响应 TIM2 更新中断，执行按键扫描、LED 计数更新、
 *          充电采样和休眠计时
 */
void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        button_ticks();

        led_system_tick++;

        if (charg.tick_flag)
            charg.tick_cnt++;

        if (sleep_timer_switch_flag)
            sleep_timer_cnt++;

        ws2812_effects_timer_isr();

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
