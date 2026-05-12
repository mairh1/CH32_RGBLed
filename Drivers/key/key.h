/**
 * @file key.h
 * @brief 按键业务逻辑层头文件
 * @details 基于multi_button中间件实现按键事件检测与分发。
 *          本模块负责业务逻辑：按键初始化、事件回调绑定、
 *          将按键事件转发至FSM状态机。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#ifndef KEY_H
#define KEY_H

#include "key_hal.h"
#include "main.h"
#include "multi_button.h"

/**
 * @defgroup KEY_APP 按键业务逻辑层
 * @brief 按键事件检测、回调与业务分发
 * @{
 */

/**
 * @brief 按键ID枚举
 * @details 定义系统中所有的物理按键标识
 */
typedef enum {
    Key_1 = 0,  /**< 按键1 */
    Key_MAX      /**< 按键数量上限 */
} Button_ID;

/**
 * @brief 初始化按键模块
 * @details 完成以下初始化工作：
 *          - 调用HAL层初始化GPIO硬件
 *          - 初始化multi_button按键对象
 *          - 绑定单击、双击、长按事件回调
 *          - 启动按键检测
 * @note 必须在系统主循环启动前调用
 */
void Key_Init(void);

/** @} */

#endif /* KEY_H */
