/**
 * @file charg.h
 * @brief 电源输入模块头文件
 * @author Maiooo
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#ifndef CHARG_H
#define CHARG_H

#include "main.h"

/** @brief CHARG 组时钟 */
#define CHARG_CLOCK  RCC_PB2Periph_GPIOA

/** @brief CHARG 引脚 */
#define CHARG_PIN    GPIO_Pin_7

/** @brief CHARG GPIO 组 */
#define CHARG_GROUP  GPIOA

/** @brief CHARG EXTI Line */
#define CHARG_EXTI_Line EXTI_Line7

/** @brief CHARG Port Source */
#define CHARG_PortSource GPIO_PortSourceGPIOA

/** @brief CHARG Pin Source */
#define CHARG_PinSource GPIO_PinSource7

/** @brief Tick 计数阈值，用于触发 ADC 采样 */
#define CHARG_TICK_THRESHOLD 100

/**
 * @brief 充电状态结构体
 */
typedef struct
{
    FlagStatus State;      /**< 充电状态：SET 表示插入，RESET 表示移除 */
    FlagStatus Tick_Flag;  /**< Tick 标志 */
    uint32_t Tick_Cnt;     /**< Tick 计数器 */
} charg_t;

extern charg_t CHARG;  /**< 充电输入状态实例 */

/**
 * @brief 初始化 CHARG GPIO
 */
void CHARG_GPIO_Init(void);

/**
 * @brief 检查充电状态并处理事件
 */
void CHARG_Check_State(void);

/**
 * @brief 初始化 CHARG 外部中断（按键唤醒）
 */
void EXTI_CHARG_INT_Init(void);

#endif /* CHARG_H */
