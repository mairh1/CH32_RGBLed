/**
 * @file key_hal.c
 * @brief 按键硬件抽象层实现文件
 * @details 封装按键GPIO初始化和电平读取等底层硬件操作，
 *          仅涉及寄存器级别的MCU驱动，不包含任何业务逻辑。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#include "key_hal.h"

/**
 * @brief 初始化按键硬件（GPIO）
 * @details 使能GPIO外设时钟，配置按键引脚为上拉输入模式。
 *          上拉输入模式下，按键未按下时引脚为高电平，
 *          按键按下时引脚被拉低至低电平。
 */
void KEY_HAL_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_PB2PeriphClockCmd(KEY_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = KEY_GPIO_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;

    GPIO_Init(KEY_GPIO_GROUP, &GPIO_InitStructure);
}

/**
 * @brief 读取按键GPIO电平
 * @details 通过按键ID查找对应的GPIO引脚，读取当前电平状态。
 *          返回0表示active电平（按键按下），返回1表示inactive电平（按键释放）。
 *
 * @param button_id 按键ID标识，用于区分不同的按键
 * @return 0: active电平(低), 1: inactive电平(高)
 */
uint8_t KEY_HAL_ReadLevel(uint8_t button_id)
{
    switch (button_id)
    {
        case 0:
            return (GPIO_ReadInputDataBit(KEY_GPIO_GROUP, KEY_GPIO_PIN) == Bit_RESET) ? 0 : 1;
        default:
            return 1;
    }
}
