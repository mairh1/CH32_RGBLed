/**
 * @file    key.c
 * @brief   按键驱动实现
 * @details 合并 HAL 层与业务层，基于 multi_button 中间件实现按键事件检测：
 *          - GPIO 初始化与电平读取
 *          - 按键对象创建与事件回调注册
 * @note    依赖：key.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#include "key.h"

/** @brief 按键1 的 Button 实例 */
static Button s_btn1;

/* ═══════════════════════════════════════════════════
 *  HAL 层
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化按键硬件（GPIO）
 * @details 使能 GPIO 外设时钟，配置按键引脚为上拉输入模式
 */
void KEY_GpioInit(void)
{
    GPIO_InitTypeDef gpio_init = {0};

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
uint8_t KEY_ReadLevel(uint8_t button_id)
{
    switch (button_id)
    {
        case 0:
            return (GPIO_ReadInputDataBit(KEY_GPIO_GROUP, KEY_GPIO_PIN) == Bit_RESET) ? 0 : 1;
        default:
            return 1;
    }
}

/* ═══════════════════════════════════════════════════
 *  按键驱动
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化按键驱动
 * @details 初始化 GPIO 硬件、multi_button 按键对象并启动扫描
 */
void KEY_Init(void)
{
    KEY_GpioInit();

    button_init(&s_btn1, KEY_ReadLevel, Bit_RESET, KEY_1);

    button_start(&s_btn1);
}

/**
 * @brief  注册按键事件回调
 * @param  event  按键事件类型
 * @param  cb     回调函数指针（可为 NULL 取消注册）
 */
void KEY_Attach(ButtonEvent event, BtnCallback cb)
{
    button_attach(&s_btn1, event, cb);
}
