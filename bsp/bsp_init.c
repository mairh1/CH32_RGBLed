/**
 * @file    bsp_init.c
 * @brief   板级总初始化实现
 * @details 聚合 NVIC 分组、调试串口、TIM2、按键、充电、ADC、LED、
 *          WS2812 等板级外设初始化。TIM2 在应用层回调注册后启动。
 * @note    依赖：bsp_init.h, debug.h, tim.h, key.h, charg.h, adc.h, led.h,
 *          ws2812_effects.h, config_clock.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#include "bsp_init.h"
#include "debug.h"
#include "tim.h"
#include "key.h"
#include "charg.h"
#include "adc.h"
#include "led.h"
#include "ws2812_effects.h"
#include "config_clock.h"
#include <stdio.h>

/**
 * @brief  板级总初始化
 */
void BSP_Init(void)
{
    /* 1. 更新系统时钟全局变量 */
    SystemCoreClockUpdate();

    /* 2. NVIC 优先级分组（1 位抢占 + 3 位子优先级） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);

    /* 3. 调试延时基线与 printf 串口 */
    Delay_Init();
    USART_Printf_Init(DEBUG_UART_BAUDRATE);

    /* 4. 配置系统 10ms 心跳定时器，回调注册后由 BSP_Start() 启动 */
    TIM2_Config(SYSTEM_TICK_PERIOD, SYSTEM_TICK_PRESCALER);

    /* 5. 按键 GPIO（multi_button 对象与回调由 app/app_key 初始化） */
    KEY_GpioInit();

    /* 6. 充电检测 GPIO */
    CHARG_Init();

    /* 7. ADC 采样外设（含 VREFINT） */
    ADC_InitPeripheral();

    /* 8. 4 颗指示 LED */
    LED_Init();

    /* 9. WS2812 特效子系统（含 TIM1 PWM + DMA） */
    ws2812_effects_init();
}

/**
 * @brief  启动板级运行时外设
 */
void BSP_Start(void)
{
    TIM2_Start();
}

/**
 * @brief  STOP 唤醒后的板级外设恢复
 */
void BSP_RestoreAfterStop(void)
{
    BSP_Init();
    BSP_Start();
}
