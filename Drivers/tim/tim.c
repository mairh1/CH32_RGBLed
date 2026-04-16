/**
 * @file tim.c
 * @brief 定时器2中断服务程序及初始化函数
 * @details 包含TIM2中断处理函数和初始化配置，用于系统定时扫描、LED更新、充电采样及休眠计时
 */

#include "tim.h"

/**
 * @brief TIM2中断服务函数
 * @details 响应TIM2更新中断，执行按键扫描、LED计数更新、充电采样和休眠计时
 * @note 由硬件自动触发，无需用户调用
 * @note 中断标志位由硬件自动清除，但需手动清除更新中断标志
 */
void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        /* 按键中断扫描 */
        button_ticks();

        /* LED系统计数更新 */
        led_system_tick++;

        /* 充电模式1s间隔采样 */
        if(CHARG.Tick_Flag)
            CHARG.Tick_Cnt++;

        /* 更新休眠计时器 */
        if(SLEEP_TIMER_SWITCH_FLAG)
            SLEEP_TIMER_CNT++;

        /* ws2812更新系统时间戳 */
        //WS2812_Effects_TimerISR();  

        /* 清理TIM2更新中断标志 */
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}

/**
 * @brief TIM2定时器中断初始化函数
 * @param arr 自动重装载值，决定定时周期
 * @param psc 预分频系数，决定定时器时钟频率
 * @details 配置TIM2为向上计数模式，使能更新中断，设置NVIC优先级
 * @note 定时周期计算公式：T = (arr * psc) / TIM_CLK
 * @warning 需确保arr和psc值在合理范围内，避免溢出
 */
void TIM2_INT_Init(uint16_t arr, uint16_t psc)
{
    NVIC_InitTypeDef NVIC_InitStructure = {0};
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure = {0};

    /* 使能TIM2时钟 */
    RCC_PB1PeriphClockCmd(RCC_PB1Periph_TIM2, ENABLE);

    /* 定时器基础配置 */
    TIM_TimeBaseInitStructure.TIM_Period = arr - 1;               // 自动重装载值
    TIM_TimeBaseInitStructure.TIM_Prescaler = psc - 1;            // 预分频系数
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;   // 时钟分频
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up; // 向上计数模式
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 1;          // 重复计数器
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

    /* 清除中断标志位 */
    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

    /* NVIC配置 */
    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;              // TIM2中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;    // 抢占优先级
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;           // 子优先级
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;              // 使能中断
    NVIC_Init(&NVIC_InitStructure);

    /* 使能TIM2更新中断 */
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    /* 启动TIM2计数器 */
    TIM_Cmd(TIM2, ENABLE);
}
