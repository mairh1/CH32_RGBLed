/**
 * @file    bsp_init.c
 * @brief   板级总初始化实现
 * @details 聚合 NVIC 分组、调试串口、TIM2、按键、充电、ADC、LED、
 *          WS2812 等板级外设初始化。TIM2 在应用层回调注册后启动。
 * @note    依赖：bsp_init.h, debug.h, tim.h, key.h, charg.h, adc.h, led.h,
 *          ws2812_effects.h, config_clock.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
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
#include "config_feature.h"
#include <stdio.h>

/**
 * @brief  板级总初始化
 */
bsp_status_t BSP_Init(void)
{
    adc_status_t adc_status;
    ws2812_status_t ws2812_status;

    /* 1. 更新系统时钟全局变量 */
    SystemCoreClockUpdate();
    if (SystemCoreClock != SYSCLK_FREQ_HZ)
    {
        return BSP_STATUS_CLOCK_MISMATCH;
    }

    /* 2. NVIC 优先级分组（1 位抢占 + 3 位子优先级） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);

    /* 3. 延时基线；生产构建不初始化调试串口 */
    Delay_Init();
#if APP_DEBUG
    USART_Printf_Init(DEBUG_UART_BAUDRATE);
#endif

    /* 4. 配置系统 10ms 心跳定时器，回调注册后由 BSP_Start() 启动 */
    TIM2_Config(SYSTEM_TICK_PERIOD, SYSTEM_TICK_PRESCALER);

    /* 5. 按键 GPIO（multi_button 对象与回调由 app/key/app_key 初始化） */
    KEY_GpioInit();

    /* 6. 充电检测 GPIO */
    CHARG_Init();

    /* 7. ADC 采样外设 */
    adc_status = ADC_InitPeripheral();
    if (adc_status != ADC_STATUS_OK)
    {
        return BSP_STATUS_ADC_TIMEOUT;
    }

    /* 8. 4 颗指示 LED */
    LED_Init();

    /* 9. WS2812 特效子系统（含 TIM1 PWM + DMA） */
    ws2812_status = ws2812_effects_init();
    if (ws2812_status != WS2812_STATUS_OK)
    {
        return BSP_STATUS_WS2812_TIMEOUT;
    }

    return BSP_STATUS_OK;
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
bsp_status_t BSP_RestoreAfterStop(void)
{
    bsp_status_t status;

    /* WFI 已返回，当前处于线程上下文；禁止在 EXTI ISR 内执行时钟恢复。 */
    SystemInit();
    status = BSP_Init();
    if (status != BSP_STATUS_OK)
    {
        return status;
    }

    BSP_Start();
    return BSP_STATUS_OK;
}
