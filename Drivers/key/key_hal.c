/**
 * @file    key_hal.c
 * @brief   按键硬件抽象层实现文件
 * @details 封装按键 GPIO 初始化和电平读取等底层硬件操作，
 *          仅涉及寄存器级别的 MCU 驱动，不包含任何业务逻辑。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#include "key_hal.h"

/**
 * @brief  初始化按键硬件（GPIO）
 * @details 使能 GPIO 外设时钟，配置按键引脚为上拉输入模式
 */
void key_hal_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init;

    RCC_PB2PeriphClockCmd(KEY_GPIO_CLK, ENABLE);

    gpio_init.GPIO_Pin = KEY_GPIO_PIN;
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_init.GPIO_Mode = GPIO_Mode_IPU;

    GPIO_Init(KEY_GPIO_GROUP, &gpio_init);
}

/**
 * @brief  读取按键 GPIO 电平
 * @param  button_id  按键 ID 标识
 * @retval 0: active电平(低), 1: inactive电平(高)
 */
uint8_t key_hal_read_level(uint8_t button_id)
{
    switch (button_id)
    {
        case 0:
            return (GPIO_ReadInputDataBit(KEY_GPIO_GROUP, KEY_GPIO_PIN) == Bit_RESET) ? 0 : 1;
        default:
            return 1;
    }
}
