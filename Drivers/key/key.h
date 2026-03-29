 /**
 * @file key.h
 * @brief 按键驱动模块头文件
 * @author Maiooo
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#ifndef KEY_H
#define KEY_H

#include "main.h"

/**
 * @brief 按键ID枚举
 */
typedef enum {
    Key_1 = 0,    ///< 按键1
    Key_MAX       ///< 按键数量上限（用于枚举边界检查）
} Button_ID;

// 按键GPIO配置
#define KEY_Group           GPIOA                      ///< 按键所在GPIO组
#define KEY_PeripheralClock RCC_PB2Periph_GPIOA       ///< 按键GPIO时钟
#define KEY_Pin             GPIO_Pin_0                 ///< 按键引脚

// 按键中断配置（备用，当前未使用）
#define KEY_EXTI_Line       EXTI_Line0
#define KEY_PortSource      GPIO_PortSourceGPIOA
#define KEY_PinSource       GPIO_PinSource0

/**
 * @brief 按键模块初始化函数声明
 */
void Key_Init(void);

#endif /* KEY_H */
