/**
 * @file    pwr.c
 * @brief   电源管理驱动实现（STOP 模式硬件控制）
 * @details 提供系统 STOP 低功耗模式的硬件序列、按键/充电器唤醒 EXTI 配置、
 *          GPIO 低功耗配置。休眠定时器逻辑与唤醒后外设恢复由应用层编排。
 * @note    依赖：pwr.h。不依赖任何 app/ 层头文件（唤醒通知通过回调）。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#include "pwr.h"
#include "_pwr_priv.h"

/** @brief 按键 STOP 唤醒回调（由 app 层注册） */
static void (*s_key_wake_cb)(void) = NULL;

/**
 * @brief  注册按键 STOP 唤醒回调
 */
void PWR_SetKeyWakeCallback(void (*cb)(void))
{
    s_key_wake_cb = cb;
}

/**
 * @brief  EXTI0 中断服务函数
 * @details 处理按键唤醒事件。STOP 唤醒后需重配时钟（WCH 惯例），
 *          故在 ISR 内调用 SystemInit。
 */
void EXTI0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY_EXTI_LINE) != RESET)
    {
        /* STOP 唤醒后重配系统时钟（WCH 惯例，需在 WFI 返回前完成） */
        SystemInit();
        SystemCoreClockUpdate();
        EXTI_ClearITPendingBit(KEY_EXTI_LINE);

        if (s_key_wake_cb != NULL)
        {
            s_key_wake_cb();
        }
    }
}

/**
 * @brief  EXTI0 中断初始化（按键唤醒）
 * @details 配置唤醒按键引脚为上拉输入模式，下降沿触发外部中断
 */
void exti_key_int_init(void)
{
    GPIO_InitTypeDef gpio_init = {0};
    EXTI_InitTypeDef exti_init = {0};
    NVIC_InitTypeDef nvic_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | KEY_GPIO_CLK, ENABLE);

    gpio_init.GPIO_Pin = KEY_GPIO_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_GPIO_GROUP, &gpio_init);

    GPIO_EXTILineConfig(KEY_PORT_SOURCE, KEY_PIN_SOURCE);
    exti_init.EXTI_Line = KEY_EXTI_LINE;
    exti_init.EXTI_Mode = EXTI_Mode_Interrupt;
    exti_init.EXTI_Trigger = EXTI_Trigger_Falling;
    exti_init.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti_init);

    nvic_init.NVIC_IRQChannel = KEY_EXTI_LINE_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 3;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

/**
 * @brief  EXTI0 中断去初始化
 * @details 禁用 NVIC 和 EXTI 中断线，清除挂起标志，
 *          并将按键引脚恢复为上拉输入模式。
 */
void exti_key_int_deinit(void)
{
    EXTI_InitTypeDef exti_init = {0};
    NVIC_InitTypeDef nvic_init = {0};
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | KEY_GPIO_CLK, ENABLE);

    /* 1. 禁用 NVIC 中断通道 */
    nvic_init.NVIC_IRQChannel = KEY_EXTI_LINE_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 3;
    nvic_init.NVIC_IRQChannelCmd = DISABLE;
    NVIC_Init(&nvic_init);

    /* 2. 禁用 EXTI 中断线 */
    exti_init.EXTI_Line = KEY_EXTI_LINE;
    exti_init.EXTI_Mode = EXTI_Mode_Interrupt;
    exti_init.EXTI_Trigger = EXTI_Trigger_Falling;
    exti_init.EXTI_LineCmd = DISABLE;
    EXTI_Init(&exti_init);

    /* 3. 清除挂起的中断标志 */
    EXTI_ClearITPendingBit(KEY_EXTI_LINE);

    /* 4. 将按键引脚恢复为普通上拉输入（移除 AFIO/EXTI 映射） */
    gpio_init.GPIO_Pin = KEY_GPIO_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_GPIO_GROUP, &gpio_init);
}

/**
 * @brief  充电检测 EXTI 中断去初始化
 * @details 禁用 NVIC 和 EXTI 中断线，清除挂起标志，
 *          并将充电检测引脚恢复为上拉输入模式。
 */
void charg_exti_int_deinit(void)
{
    EXTI_InitTypeDef exti_init = {0};
    NVIC_InitTypeDef nvic_init = {0};
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | CHARG_GPIO_CLK, ENABLE);

    /* 1. 禁用 NVIC 中断通道 */
    nvic_init.NVIC_IRQChannel = CHARG_EXTI_LINE_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 3;
    nvic_init.NVIC_IRQChannelCmd = DISABLE;
    NVIC_Init(&nvic_init);

    /* 2. 禁用 EXTI 中断线 */
    exti_init.EXTI_Line = CHARG_EXTI_LINE;
    exti_init.EXTI_Mode = EXTI_Mode_Interrupt;
    exti_init.EXTI_Trigger = EXTI_Trigger_Falling;
    exti_init.EXTI_LineCmd = DISABLE;
    EXTI_Init(&exti_init);

    /* 3. 清除挂起的中断标志 */
    EXTI_ClearITPendingBit(CHARG_EXTI_LINE);

    /* 4. 将充电检测引脚恢复为普通上拉输入（移除 AFIO/EXTI 映射） */
    gpio_init.GPIO_Pin = CHARG_GPIO_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GPIO_PORT, &gpio_init);
}

/**
 * @brief  将所有 GPIO 设置为下拉输入模式
 * @details 为降低休眠功耗，将 GPIOA/GPIOB/GPIOC/GPIOD 所有引脚
 *          配置为下拉输入模式，同时禁用 SWJ 调试接口
 */
void set_all_gpio_ipd(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    gpio_init.GPIO_Pin = GPIO_Pin_All;
    gpio_init.GPIO_Mode = GPIO_Mode_IPD;

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
    GPIO_Init(GPIOA, &gpio_init);

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOB, ENABLE);
    GPIO_Init(GPIOB, &gpio_init);

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_Init(GPIOC, &gpio_init);

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD, ENABLE);
    GPIO_Init(GPIOD, &gpio_init);

    GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);
}

/**
 * @brief  执行 STOP 模式硬件进入序列
 * @details 将所有 GPIO 置下拉以降低漏电，切断 USB-PD 供电，
 *          配置按键与充电器 EXTI 唤醒源，最后执行 WFI 进入 STOP。
 *          调用前由 app 层负责关闭指示 LED、ADC 前端等外设准备。
 */
void pwr_enter_stop_hw(void)
{
    set_all_gpio_ipd();

    /* 切断 USB-PD CC1/CC2 供电以降低 STOP 漏电 */
    RCC_HBPeriphClockCmd(RCC_HBPeriph_USBPD, ENABLE);
    USBPD->PORT_CC1 &= ~USBPD_CC_DISABLE_BIT;
    USBPD->PORT_CC2 &= ~USBPD_CC_DISABLE_BIT;

    /* 使能 PWR 外设时钟 */
    RCC_PB1PeriphClockCmd(RCC_PB1Periph_PWR, ENABLE);

    /* 配置唤醒源：按键 + 充电器插入 */
    exti_key_int_init();
    CHARG_ExtiIntInit();

    PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);
}
