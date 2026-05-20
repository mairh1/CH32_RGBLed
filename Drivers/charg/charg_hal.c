/**
 * @file    charg_hal.c
 * @brief   充电检测硬件抽象层（HAL）实现
 * @details 实现 CH32L103 充电器插入/移除检测的底层硬件操作，包括：
 *          - GPIO 引脚初始化（上拉输入）
 *          - EXTI 外部中断初始化（下降沿触发，用于STOP模式唤醒）
 *          - EXTI9_5 中断服务程序（充电器插入唤醒处理）
 *          - GPIO 引脚电平读取封装
 *          本文件不包含任何业务逻辑（如状态检测、FSM事件分发、LED控制等）。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 * @copyright Copyright (c) 2026
 */

#include "charg_hal.h"
#include <stdbool.h>

/*============================================================================*/
/*                          外部依赖声明                                        */
/*============================================================================*/

/**
 * @brief 系统休眠唤醒标志位（定义于 pwr 模块）
 * @note  由 EXTI9_5_IRQHandler 中断服务程序置位，
 *        由 system_sleep_wake_callback 消费并清除。
 */
extern bool SleepWakeFlag;

/*============================================================================*/
/*                          中断服务程序                                        */
/*============================================================================*/

/**
 * @brief  EXTI9_5 中断服务函数（充电器插入唤醒中断）
 * @param  无
 * @retval 无
 * @note   处理 CHARG_PIN（EXTI Line7）下降沿触发的中断：
 *         1. 恢复系统时钟配置（从 STOP 模式唤醒后时钟需要重新初始化）
 *         2. 清除 EXTI Line7 中断挂起标志
 *         3. 设置系统唤醒标志 SleepWakeFlag
 *         此中断用于在 MCU 处于 STOP 低功耗模式时，
 *         通过充电器插入事件唤醒系统。
 * @warning 此函数为中断处理函数，需保持简短高效。
 *          属性 WCH-Interrupt-fast 使用硬件压栈优化中断响应速度。
 */
void EXTI9_5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI9_5_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line7) != RESET)
    {
        SystemInit();
        SystemCoreClockUpdate();
        EXTI_ClearITPendingBit(EXTI_Line7);
        SleepWakeFlag = true;
    }
}

/*============================================================================*/
/*                          HAL函数实现                                        */
/*============================================================================*/

/**
 * @brief  初始化充电检测 GPIO
 * @details 使能 CHARG_GROUP 时钟，配置 CHARG_PIN 为上拉输入模式（IPU）。
 *          上拉输入模式确保充电器未插入时引脚默认为高电平。
 *          充电器插入后会将引脚拉低，形成下降沿触发外部中断。
 * @param  无
 * @retval 无
 * @note   此函数仅初始化 GPIO，不包括 EXTI/NVIC 配置。
 *         如需使能充电器插入唤醒功能，请额外调用 EXTI_CHARG_INT_Init()。
 * @code
 *         CHARG_GPIO_Init();
 * @endcode
 */
void CHARG_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_PB2PeriphClockCmd(CHARG_CLOCK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = CHARG_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GROUP, &GPIO_InitStructure);
}

/**
 * @brief  初始化充电检测外部中断（STOP模式唤醒）
 * @details 完整的 EXTI 外部中断初始化流程：
 *          1. 使能 AFIO 复用时钟和 CHARG GPIO 时钟
 *          2. 配置 CHARG_PIN 为上拉输入模式
 *          3. 映射 GPIO 引脚到 EXTI Line7
 *          4. 配置 EXTI Line7 为下降沿触发中断模式
 *          5. 配置 NVIC 中断优先级（抢占优先级0，子优先级0）并使能
 * @param  无
 * @retval 无
 * @note   下降沿触发对应充电器插入事件（引脚电平由高变低）。
 *         中断触发后将调用 EXTI9_5_IRQHandler() 处理唤醒逻辑。
 * @warning 此函数会重新初始化 GPIO 引脚模式，
 *          通常与 CHARG_GPIO_Init() 二选一调用即可。
 * @code
 *         EXTI_CHARG_INT_Init();
 * @endcode
 */
void EXTI_CHARG_INT_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    EXTI_InitTypeDef EXTI_InitStructure = {0};
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | CHARG_CLOCK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = CHARG_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GROUP, &GPIO_InitStructure);

    GPIO_EXTILineConfig(CHARG_PortSource, CHARG_PinSource);
    EXTI_InitStructure.EXTI_Line = CHARG_EXTI_Line;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief  读取充电检测引脚电平
 * @param  无
 * @retval FlagStatus: SET（高电平）-充电器已移除, RESET（低电平）-充电器已插入
 * @note   封装 GPIO_ReadInputDataBit 函数调用，为上层业务逻辑提供统一的
 *         硬件抽象接口。上层代码无需直接操作 GPIO 寄存器。
 *         充电器引脚逻辑：
 *         - 未插入：上拉电阻维持高电平 → 返回 SET
 *         - 已插入：充电器将引脚拉低 → 返回 RESET
 * @code
 *         if (CHARG_GPIO_ReadPin() == RESET) {
 *             // 充电器已插入，执行业务逻辑
 *         }
 * @endcode
 */
FlagStatus CHARG_GPIO_ReadPin(void)
{
    return GPIO_ReadInputDataBit(CHARG_GROUP, CHARG_PIN);
}
