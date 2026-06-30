/**
 * @file    key.h
 * @brief   按键驱动头文件
 * @details 基于 multi_button 中间件实现按键事件检测。包含硬件抽象层
 *          （GPIO 初始化和电平读取）与上层按键对象绑定接口。
 * @note    依赖：ch32l103.h, multi_button.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-26
 */

#ifndef KEY_H
#define KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"
#include "multi_button.h"
#include <stdbool.h>

/* ═══════════════════════════════════════════════════
 *  GPIO 配置宏
 * ═══════════════════════════════════════════════════ */
#define KEY_GPIO_GROUP          GPIOB               /**< 按键 GPIO 端口组 */
#define KEY_GPIO_CLK            RCC_PB2Periph_GPIOB /**< 按键 GPIO 外设时钟 */
#define KEY_GPIO_PIN            GPIO_Pin_0          /**< 按键 GPIO 引脚 */

/* ═══════════════════════════════════════════════════
 *  EXTI 配置宏
 * ═══════════════════════════════════════════════════ */
#define KEY_EXTI_LINE           EXTI_Line0          /**< 按键外部中断线 */
#define KEY_EXTI_LINE_IRQn      EXTI0_IRQn           /**< 按键 EXTI 中断向量（pwr 驱动也使用） */
#define KEY_PORT_SOURCE         GPIO_PortSourceGPIOB /**< 按键端口源 */
#define KEY_PIN_SOURCE          GPIO_PinSource0     /**< 按键引脚源 */

/* ═══════════════════════════════════════════════════
 *  常量
 * ═══════════════════════════════════════════════════ */
#define KEY_1       0U   /**< 按键1 ID */
#define KEY_MAX     1U   /**< 按键数量上限 */

/**
 * @brief 按键 GPIO 引脚电平值
 */
typedef enum {
    KEY_LEVEL_RELEASED = 1,   /**< 按键释放（高电平） */
    KEY_LEVEL_PRESSED  = 0    /**< 按键按下（低电平） */
} key_level_t;

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/* --- 硬件抽象层 --- */

/**
 * @brief  初始化按键硬件（GPIO）
 * @details 配置按键 GPIO 引脚为上拉输入模式，使能外设时钟
 */
void KEY_GpioInit(void);

/**
 * @brief  读取按键 GPIO 电平
 * @param  button_id  按键 ID 标识
 * @retval 0: 按键按下(active电平), 1: 按键释放(inactive电平)
 */
uint8_t KEY_ReadLevel(uint8_t button_id);

/* --- 按键驱动 --- */

/**
 * @brief  初始化按键驱动
 * @details 初始化 GPIO 硬件、multi_button 按键对象。事件回调通过
 *          KEY_Attach() 由应用层注册。
 */
void KEY_Init(void);

/**
 * @brief  注册按键事件回调
 * @param  event  按键事件类型（BTN_SINGLE_CLICK / BTN_DOUBLE_CLICK / ...）
 * @param  cb     回调函数指针（可为 NULL 取消注册）
 */
void KEY_Attach(ButtonEvent event, BtnCallback cb);

#ifdef __cplusplus
}
#endif
#endif /* KEY_H */
