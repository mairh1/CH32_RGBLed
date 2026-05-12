/**
 * @file led_hal.c
 * @brief LED硬件抽象层实现文件
 * @details 封装LED GPIO初始化和寄存器级别状态控制等底层硬件操作，
 *          仅涉及寄存器级别的MCU驱动，不包含任何业务逻辑。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#include "led_hal.h"

/**
 * @brief LED GPIO引脚表
 * @details 按LedId索引存储各LED对应的GPIO引脚号
 */
static const uint16_t led_pin_table[LED_HW_COUNT] = {
    LED1_GPIO_PIN,
    LED2_GPIO_PIN,
    LED3_GPIO_PIN,
    LED4_GPIO_PIN
};

/**
 * @brief 初始化LED硬件（GPIO）
 * @details 使能GPIOA外设时钟，配置PA2-PA5为50MHz推挽输出模式，
 *          并将所有LED引脚置低（熄灭状态）。
 */
void LED_HAL_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_PB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN | LED4_GPIO_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;

    GPIO_Init(LED_GPIO_GROUP, &GPIO_InitStructure);

    GPIO_ResetBits(LED_GPIO_GROUP, LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN | LED4_GPIO_PIN);
}

/**
 * @brief 硬件层设置单个LED状态
 * @details 通过GPIO置位/清除寄存器直接控制LED亮灭。
 *          高电平点亮，低电平熄灭。
 *
 * @param led_id LED编号
 * @param state true为点亮(BSHR置位)，false为熄灭(BCR清零)
 */
void LED_HAL_SetState(LedId led_id, bool state)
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
