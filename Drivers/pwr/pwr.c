/**
 * @file    pwr.c
 * @brief   电源管理模块实现文件（休眠/唤醒控制）
 * @details 实现系统 STOP 模式休眠控制、EXTI 按键唤醒中断配置、
 *          唤醒后系统恢复以及 GPIO 低功耗模式设置。
 * @author  Maiooo
 * @version 1.1
 * @date    2026-05-14
 */

#include "pwr.h"

/** @brief 休眠唤醒标志位 */
bool sleep_wake_flag;

/** @brief 休眠计时器开关标志 */
FunctionalState sleep_timer_switch_flag;

/** @brief 休眠计数值 */
uint32_t sleep_timer_cnt;

/**
 * @brief  EXTI0 中断服务函数
 * @details 处理按键唤醒事件
 */
void EXTI0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY_EXTI_LINE) != RESET)
    {
        SystemInit();
        SystemCoreClockUpdate();
        sleep_wake_flag = true;
        EXTI_ClearITPendingBit(KEY_EXTI_LINE);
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
 * @details 将按键引脚恢复为上拉输入模式，移除 EXTI 中断配置
 */
void exti_key_int_deinit(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | KEY_GPIO_CLK, ENABLE);

    gpio_init.GPIO_Pin = KEY_GPIO_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_GPIO_GROUP, &gpio_init);

    // printf("KEY0 Wake_up\r\n");
}

/**
 * @brief  进入 STOP 休眠模式
 * @details 根据系统状态机当前状态控制休眠流程
 */
void system_enter_stop_mode(void)
{
    uint8_t state = fsm_get_state(&my_fsm);

    if (state == STATE_IDLE)
    {
        sleep_timer_switch_flag = ENABLE;
    }
    else
    {
        sleep_timer_switch_flag = DISABLE;
        sleep_timer_cnt = 0;
    }

    if (sleep_timer_cnt >= SLEEP_TIMER)
    {
        // printf("进入休眠模式！\n");

        for (uint8_t i = 0; i < LED_COUNT; i++)
        {
            multi_led_off((LedId)i);
        }

        adc_set_enable_pin(DISABLE);

        set_all_gpio_ipd();

        RCC_HBPeriphClockCmd(RCC_HBPeriph_USBPD, ENABLE);
        USBPD->PORT_CC1 &= ~(0x01 << 1);
        USBPD->PORT_CC2 &= ~(0x01 << 1);
        RCC_PB1PeriphClockCmd(RCC_PB1Periph_PWR, ENABLE);

        exti_key_int_init();
        charg_exti_int_init();

        sleep_timer_cnt = 0;
        sleep_timer_switch_flag = DISABLE;

        PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);
    }
}

/**
 * @brief  休眠唤醒回调函数
 * @details 处理唤醒后的系统恢复操作
 */
void system_sleep_wake_callback(void)
{
    if (sleep_wake_flag)
    {
        sleep_wake_flag = false;

        EXTI_DeInit();

        tim2_int_init(100, 9600);

        exti_key_int_deinit();

        charg_gpio_init();

        Delay_Init();

        USART_Printf_Init(115200);

        adc_init_peripheral();

        adc_set_enable_pin(ENABLE);
        
        // 读取一次电压，确保 DMA 缓冲区数据更新
        (void)adc_get_voltage();

        multi_led_init();

        ws2812_effects_init();
    }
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
