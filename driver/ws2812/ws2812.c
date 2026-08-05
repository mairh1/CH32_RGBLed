/**
 * @file    ws2812.c
 * @brief   WS2812 LED 驱动实现
 * @details 合并 HAL 层与上层 API，基于 TIM1 PWM + DMA 驱动 WS2812 LED 灯串：
 *          - GPIO/定时器/DMA 初始化与中断服务
 *          - HSV 颜色管理、转换与 GRB 比特流生成
 *          - 帧刷新与电源控制
 * @note    依赖：ws2812.h, _ws2812_priv.h, ws2812_effects.h。
 *          不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#include "ws2812.h"
#include "_ws2812_priv.h"
#include "ws2812_effects.h"
#include <string.h>

extern void Delay_Ms(uint32_t ms);

/* ═══════════════════════════════════════════════════
 *  私有数据
 * ═══════════════════════════════════════════════════ */

/** @brief DMA 传输完成标志（1=空闲可发新帧） */
static volatile uint8_t s_dma_transfer_complete = 1;

/** @brief DMA 传输缓冲区（TIM1 CH1 比较值序列） */
static uint16_t s_ws2812_buffer[WS2812_BUF_SIZE];

/** @brief 各 LED 当前 HSV 颜色 */
static hsv_color_t s_led_colors[WS2812_NUM_LEDS];

/** @brief 比特到 PWM 比较值查找表（T0H/T1H） */
static const uint8_t s_bit_to_pwm[2] = { WS2812_T0H_CYCLES, WS2812_T1H_CYCLES };

/* ═══════════════════════════════════════════════════
 *  静态函数声明
 * ═══════════════════════════════════════════════════ */
static hsv_color_t ws2812_clamp_hsv(hsv_color_t hsv);
static void ws2812_hsv_to_rgb(hsv_color_t hsv, uint8_t *r, uint8_t *g, uint8_t *b);
static void ws2812_update_buffer(void);

/* ═══════════════════════════════════════════════════
 *  DMA 中断服务程序
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  DMA1 通道5 中断处理函数
 * @details 传输完成后关闭定时器和 DMA，并设置完成标志
 */
void DMA1_Channel5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void DMA1_Channel5_IRQHandler(void)
{
    if (DMA_GetITStatus(WS2812_DMA_IT_TC))
    {
        TIM_Cmd(WS2812_TIM, DISABLE);
        DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);

        DMA_ClearITPendingBit(WS2812_DMA_IT_TC);

        s_dma_transfer_complete = 1;
    }
}

/* ═══════════════════════════════════════════════════
 *  HAL 层初始化
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  GPIO 初始化
 * @details 配置 PA8 为复用推挽输出模式 (TIM1_CH1)，PA6 为推挽输出控制电源
 */
static void ws2812_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);

    gpio_init.GPIO_Pin = WS2812_DATA_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WS2812_DATA_PORT, &gpio_init);

    gpio_init.GPIO_Pin = WS2812_POWER_PIN;
    gpio_init.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WS2812_POWER_PORT, &gpio_init);

    WS2812_POWER_PORT->BCR = WS2812_POWER_PIN;
}

/**
 * @brief  关闭 WS2812 电源
 */
static void ws2812_power_off(void)
{
    WS2812_POWER_PORT->BCR = WS2812_POWER_PIN;
}

/**
 * @brief  打开 WS2812 电源
 */
static void ws2812_power_on(void)
{
    WS2812_POWER_PORT->BSHR = WS2812_POWER_PIN;
}

/**
 * @brief  定时器初始化
 * @details 配置 TIM1 为 PWM 模式，8MHz 时钟频率
 */
static void ws2812_tim_init(void)
{
    TIM_TimeBaseInitTypeDef tim_base = {0};
    TIM_OCInitTypeDef tim_oc = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_TIM1, ENABLE);

    tim_base.TIM_Period = 10 - 1;
    tim_base.TIM_Prescaler = SystemCoreClock / 8000000 - 1;
    tim_base.TIM_ClockDivision = TIM_CKD_DIV1;
    tim_base.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(WS2812_TIM, &tim_base);

    tim_oc.TIM_OCMode = TIM_OCMode_PWM1;
    tim_oc.TIM_OutputState = TIM_OutputState_Enable;
    tim_oc.TIM_Pulse = 0;
    tim_oc.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(WS2812_TIM, &tim_oc);

    TIM_OC1PreloadConfig(WS2812_TIM, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(WS2812_TIM, ENABLE);

    TIM_CtrlPWMOutputs(WS2812_TIM, ENABLE);

    TIM_DMACmd(WS2812_TIM, TIM_DMA_Update, ENABLE);
}

/**
 * @brief  DMA 初始化
 * @details 配置 DMA 通道5 用于 TIM1_CH1 数据传输
 */
static void ws2812_dma_init(void)
{
    DMA_InitTypeDef dma_init = {0};
    NVIC_InitTypeDef nvic_init = {0};

    RCC_HBPeriphClockCmd(RCC_HBPeriph_DMA1, ENABLE);

    DMA_DeInit(WS2812_DMA_CHANNEL);
    DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);
    dma_init.DMA_PeripheralBaseAddr = (uint32_t)&WS2812_TIM->CH1CVR;
    dma_init.DMA_MemoryBaseAddr = (uint32_t)s_ws2812_buffer;
    dma_init.DMA_DIR = DMA_DIR_PeripheralDST;
    dma_init.DMA_BufferSize = WS2812_BUF_SIZE;
    dma_init.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma_init.DMA_MemoryInc = DMA_MemoryInc_Enable;
    dma_init.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma_init.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    dma_init.DMA_Mode = DMA_Mode_Normal;
    dma_init.DMA_Priority = DMA_Priority_VeryHigh;
    dma_init.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(WS2812_DMA_CHANNEL, &dma_init);

    DMA_ITConfig(WS2812_DMA_CHANNEL, DMA_IT_TC, ENABLE);

    nvic_init.NVIC_IRQChannel = WS2812_DMA_IRQn;
    nvic_init.NVIC_IRQChannelPreemptionPriority = 0;
    nvic_init.NVIC_IRQChannelSubPriority = 2;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);

    s_dma_transfer_complete = 1;
}

/* ═══════════════════════════════════════════════════
 *  HSV 颜色处理（静态工具函数）
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  限制 HSV 颜色范围
 */
static hsv_color_t ws2812_clamp_hsv(hsv_color_t hsv)
{
    hsv.hue = hsv.hue % 360;
    if (hsv.saturation > 255)
    {
        hsv.saturation = 255;
    }
    if (hsv.value > 255)
    {
        hsv.value = 255;
    }
    return hsv;
}

/**
 * @brief  HSV 转 RGB（定点运算，无浮点）
 */
static void ws2812_hsv_to_rgb(hsv_color_t hsv, uint8_t *r, uint8_t *g, uint8_t *b)
{
    uint8_t region, remainder_p, p, q, t;

    if (hsv.saturation == 0)
    {
        *r = hsv.value;
        *g = hsv.value;
        *b = hsv.value;
        return;
    }

    region = (uint8_t)(hsv.hue / 60);
    remainder_p = (uint8_t)((uint32_t)(hsv.hue % 60) * 255 / 60);

    p = (uint8_t)((uint32_t)hsv.value * (255 - hsv.saturation) / 255);
    q = (uint8_t)((uint32_t)hsv.value * (255 - ((uint32_t)hsv.saturation * remainder_p / 255)) / 255);
    t = (uint8_t)((uint32_t)hsv.value * (255 - ((uint32_t)hsv.saturation * (255 - remainder_p) / 255)) / 255);

    switch (region)
    {
        case 0:
            *r = hsv.value; *g = t; *b = p; break;
        case 1:
            *r = q; *g = hsv.value; *b = p; break;
        case 2:
            *r = p; *g = hsv.value; *b = t; break;
        case 3:
            *r = p; *g = q; *b = hsv.value; break;
        case 4:
            *r = t; *g = p; *b = hsv.value; break;
        default:
            *r = hsv.value; *g = p; *b = q; break;
    }
}

/**
 * @brief  将 HSV 颜色数组转换为 DMA 缓冲区内容
 * @details 按 WS2812 原生 GRB 顺序、MSB 在前，每比特填入对应 PWM 比较值，
 *          末尾追加复位周期
 */
static void ws2812_update_buffer(void)
{
    uint32_t buf_idx = 0;
    uint8_t r, g, b;

    for (uint16_t led = 0; led < WS2812_NUM_LEDS; led++)
    {
        ws2812_hsv_to_rgb(s_led_colors[led], &r, &g, &b);

        for (int8_t bit = 7; bit >= 0; bit--)
        {
            s_ws2812_buffer[buf_idx++] = s_bit_to_pwm[(g >> bit) & 1];
        }
        for (int8_t bit = 7; bit >= 0; bit--)
        {
            s_ws2812_buffer[buf_idx++] = s_bit_to_pwm[(r >> bit) & 1];
        }
        for (int8_t bit = 7; bit >= 0; bit--)
        {
            s_ws2812_buffer[buf_idx++] = s_bit_to_pwm[(b >> bit) & 1];
        }
    }

    for (uint16_t i = 0; i < WS2812_RESET_CYCLES; i++)
    {
        s_ws2812_buffer[buf_idx++] = 0;
    }
}

/* ═══════════════════════════════════════════════════
 *  公开 API
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  WS2812 驱动初始化
 */
ws2812_status_t ws2812_init(void)
{
    ws2812_gpio_init();
    ws2812_tim_init();
    ws2812_dma_init();

    memset(s_led_colors, 0, sizeof(s_led_colors));

    ws2812_update_buffer();
    return ws2812_update();
}

/**
 * @brief  设置单个 LED 的 HSV 颜色
 */
void ws2812_set_hsv(uint16_t index, hsv_color_t hsv)
{
    if (index >= WS2812_NUM_LEDS)
    {
        return;
    }

    s_led_colors[index] = ws2812_clamp_hsv(hsv);
}

/**
 * @brief  设置所有 LED 的 HSV 颜色
 */
void ws2812_set_all_hsv(hsv_color_t hsv)
{
    hsv = ws2812_clamp_hsv(hsv);

    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        s_led_colors[i] = hsv;
    }
}

/**
 * @brief  清除所有 LED（关闭）
 */
void ws2812_clear_all(void)
{
    hsv_color_t black = { 0, 0, 0 };
    ws2812_set_all_hsv(black);
}

/**
 * @brief  更新 LED 显示
 * @details 有界等待上一帧 DMA 完成，然后启动新一帧传输。
 *          超时时关闭 TIM/DMA 与灯串电源，防止故障状态持续输出。
 */
ws2812_status_t ws2812_update(void)
{
    uint32_t timeout = WS2812_DMA_TIMEOUT_LOOPS;

    while (s_dma_transfer_complete == 0)
    {
        if (--timeout == 0U)
        {
            TIM_Cmd(WS2812_TIM, DISABLE);
            DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);
            DMA_ClearITPendingBit(WS2812_DMA_IT_TC);
            s_dma_transfer_complete = 1;
            ws2812_power_off();
            return WS2812_STATUS_DMA_TIMEOUT;
        }
    }

    s_dma_transfer_complete = 0;

    ws2812_update_buffer();

    DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);
    DMA_SetCurrDataCounter(WS2812_DMA_CHANNEL, WS2812_BUF_SIZE);
    DMA_Cmd(WS2812_DMA_CHANNEL, ENABLE);

    TIM_Cmd(WS2812_TIM, DISABLE);
    TIM_SetCounter(WS2812_TIM, 0);
    TIM_Cmd(WS2812_TIM, ENABLE);

    return WS2812_STATUS_OK;
}

/**
 * @brief  获取 LED 数量
 */
uint16_t ws2812_get_num_leds(void)
{
    return WS2812_NUM_LEDS;
}

/**
 * @brief  获取单个 LED 的 HSV 颜色
 */
void ws2812_get_hsv(uint16_t index, hsv_color_t *hsv)
{
    if ((index >= WS2812_NUM_LEDS) || (hsv == NULL))
    {
        return;
    }

    *hsv = s_led_colors[index];
}

/**
 * @brief  WS2812 电源开启时序
 */
void ws2812_power_on_sequence(void)
{
    ws2812_power_on();
    Delay_Ms(5);
}

/**
 * @brief  WS2812 电源关闭时序
 */
void ws2812_power_off_sequence(void)
{
    ws2812_effects_stop();
    ws2812_power_off();
}
