/**
 * @file    charg_hal.c
 * @brief   充电检测硬件抽象层（HAL）实现
 * @details 实现 CH32L103 充电器插入/移除检测的底层硬件操作
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#include "charg_hal.h"
#include <stdbool.h>

extern bool sleep_wake_flag;

/**
 * @brief  EXTI9_5 中断服务函数（充电器插入唤醒中断）
 * @note   处理 CHARG_PIN（EXTI Line7）下降沿触发的中断
 */
void EXTI9_5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI9_5_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line7) != RESET)
    {
        SystemInit();
        SystemCoreClockUpdate();
        EXTI_ClearITPendingBit(EXTI_Line7);
        sleep_wake_flag = true;
    }
}

/**
 * @brief  初始化充电检测 GPIO
 * @details 配置 CHARG_PIN 为上拉输入模式（IPU）
 */
void charg_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init;

    RCC_PB2PeriphClockCmd(CHARG_CLOCK, ENABLE);

    gpio_init.GPIO_Pin = CHARG_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GROUP, &gpio_init);
}

/**
 * @brief  初始化充电检测外部中断（STOP 模式唤醒）
 * @details 配置 EXTI Line7 为下降沿触发中断模式
 */
void charg_exti_int_init(void)
{
    GPIO_InitTypeDef gpio_init = {0};
    EXTI_InitTypeDef exti_init = {0};
    NVIC_InitTypeDef nvic_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | CHARG_CLOCK, ENABLE);

    gpio_init.GPIO_Pin = CHARG_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GROUP, &gpio_init);

    GPIO_EXTILineConfig(CHARG_PortSource, CHARG_PinSource);
    exti_init.EXTI_Line = CHARG_EXTI_Line;
    exti_init.EXTI_Mode = EXTI_Mode_Interrupt;
    exti_init.EXTI_Trigger = EXTI_Trigger_Falling;
    exti_init.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti_init);

    nvic_init.NVIC_IRQChannel = EXTI9_5_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 3;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

/**
 * @brief  读取充电检测引脚电平
 * @retval FlagStatus: SET（高电平）-充电器已移除, RESET（低电平）-充电器已插入
 */
FlagStatus charg_gpio_read_pin(void)
{
    return GPIO_ReadInputDataBit(CHARG_GROUP, CHARG_PIN);
}
