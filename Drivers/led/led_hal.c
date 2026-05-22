/**
 * @file    led_hal.c
 * @brief   LED 硬件抽象层实现文件
 * @details 封装 LED GPIO 初始化和寄存器级别状态控制等底层硬件操作
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#include "led_hal.h"

/** @brief LED GPIO 引脚表 */
static const uint16_t led_pin_table[LED_HW_COUNT] = {
    LED1_GPIO_PIN,
    LED2_GPIO_PIN,
    LED3_GPIO_PIN,
    LED4_GPIO_PIN
};

/**
 * @brief  初始化 LED 硬件（GPIO）
 * @details 使能 GPIOA 外设时钟，配置 PA2-PA5 为 50MHz 推挽输出模式
 */
void led_hal_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init;

    RCC_PB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    gpio_init.GPIO_Pin = LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN | LED4_GPIO_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_Out_PP;

    GPIO_Init(LED_GPIO_GROUP, &gpio_init);

    GPIO_ResetBits(LED_GPIO_GROUP, LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN | LED4_GPIO_PIN);
}

/**
 * @brief  硬件层设置单个 LED 状态
 * @param  led_id  LED 编号
 * @param  state   true 为点亮，false 为熄灭
 */
void led_hal_set_state(LedId led_id, bool state)
{
    if (led_id >= LED_HW_COUNT) {
        return;
    }

    uint16_t pin = led_pin_table[led_id];

    if (state) {
        LED_GPIO_GROUP->BSHR = pin;
    } else {
        LED_GPIO_GROUP->BCR = pin;
    }
}
