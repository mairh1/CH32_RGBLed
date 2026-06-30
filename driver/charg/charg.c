/**
 * @file    charg.c
 * @brief   充电检测驱动实现
 * @details 合并 HAL 层与充电状态管理，基于 CH32L103：
 *          - GPIO/EXTI 初始化与中断服务
 *          - STOP 模式唤醒回调机制
 *          - 充电状态维护与定时计数
 * @note    依赖：charg.h, _charg_priv.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-26
 */

#include "charg.h"
#include "_charg_priv.h"
#include <stdbool.h>

/* ═══════════════════════════════════════════════════
 *  充电检测私有实例
 * ═══════════════════════════════════════════════════ */
static charg_t s_charg = { RESET, RESET, 0 };

/* ═══════════════════════════════════════════════════
 *  STOP 唤醒回调
 * ═══════════════════════════════════════════════════ */

/** @brief STOP 唤醒回调类型 */
typedef void (*charg_wake_cb_t)(void);
static charg_wake_cb_t s_wake_cb = NULL;

/**
 * @brief  注册 STOP 唤醒回调
 * @param  cb  唤醒回调函数指针
 */
void CHARG_SetWakeCallback(void (*cb)(void))
{
    s_wake_cb = cb;
}

/* ═══════════════════════════════════════════════════
 *  中断服务程序
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  EXTI9_5 中断服务函数（充电器插入唤醒中断）
 * @note   处理 CHARG_GPIO_PIN（EXTI Line7）下降沿触发的中断。
 *         STOP 模式唤醒后需重配时钟（WCH 惯例），故在 ISR 内调用 SystemInit。
 */
void EXTI9_5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI9_5_IRQHandler(void)
{
    if (EXTI_GetITStatus(CHARG_EXTI_LINE) != RESET)
    {
        /* STOP 唤醒后重配系统时钟（WCH 惯例，需在 WFI 返回前完成） */
        SystemInit();
        SystemCoreClockUpdate();
        EXTI_ClearITPendingBit(CHARG_EXTI_LINE);

        if (s_wake_cb != NULL)
        {
            s_wake_cb();
        }
    }
}

/* ═══════════════════════════════════════════════════
 *  HAL 层初始化
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化充电检测 GPIO
 * @details 配置 CHARG_GPIO_PIN 为上拉输入模式（IPU）
 */
void CHARG_GpioInit(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(CHARG_GPIO_CLK, ENABLE);

    gpio_init.GPIO_Pin = CHARG_GPIO_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GPIO_PORT, &gpio_init);
}

/**
 * @brief  初始化充电检测外部中断（STOP 模式唤醒）
 * @details 配置 EXTI Line7 为下降沿触发中断模式
 */
void CHARG_ExtiIntInit(void)
{
    GPIO_InitTypeDef gpio_init = {0};
    EXTI_InitTypeDef exti_init = {0};
    NVIC_InitTypeDef nvic_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | CHARG_GPIO_CLK, ENABLE);

    gpio_init.GPIO_Pin = CHARG_GPIO_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GPIO_PORT, &gpio_init);

    GPIO_EXTILineConfig(CHARG_PORT_SOURCE, CHARG_PIN_SOURCE);
    exti_init.EXTI_Line = CHARG_EXTI_LINE;
    exti_init.EXTI_Mode = EXTI_Mode_Interrupt;
    exti_init.EXTI_Trigger = EXTI_Trigger_Falling;
    exti_init.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti_init);

    nvic_init.NVIC_IRQChannel = CHARG_EXTI_LINE_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 3;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

/**
 * @brief  读取充电检测引脚电平
 * @retval FlagStatus: SET（高电平）-充电器已移除, RESET（低电平）-充电器已插入
 */
FlagStatus CHARG_GpioReadPin(void)
{
    return GPIO_ReadInputDataBit(CHARG_GPIO_PORT, CHARG_GPIO_PIN);
}

/* ═══════════════════════════════════════════════════
 *  充电状态管理
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化充电检测驱动
 */
void CHARG_Init(void)
{
    CHARG_GpioInit();
}

/**
 * @brief  充电定时中断回调
 * @details 由 TIM2 中断调用，当采样使能标志置位时递增 tick 计数
 */
void CHARG_TickIsr(void)
{
    if (s_charg.tick_flag)
    {
        s_charg.tick_cnt++;
    }
}

/**
 * @brief  获取充电器插入状态
 */
FlagStatus CHARG_GetState(void)
{
    return s_charg.state;
}

/**
 * @brief  设置充电器插入状态
 */
void CHARG_SetState(FlagStatus state)
{
    s_charg.state = state;
}

/**
 * @brief  获取采样使能标志
 */
FlagStatus CHARG_GetTickFlag(void)
{
    return s_charg.tick_flag;
}

/**
 * @brief  设置采样使能标志
 */
void CHARG_SetTickFlag(FlagStatus flag)
{
    s_charg.tick_flag = flag;
}

/**
 * @brief  获取 tick 计数值
 */
uint32_t CHARG_GetTickCnt(void)
{
    return s_charg.tick_cnt;
}

/**
 * @brief  设置 tick 计数值
 */
void CHARG_SetTickCnt(uint32_t cnt)
{
    s_charg.tick_cnt = cnt;
}

/**
 * @brief  读取充电检测引脚电平
 */
FlagStatus CHARG_ReadPin(void)
{
    return CHARG_GpioReadPin();
}
