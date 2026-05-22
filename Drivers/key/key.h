/**
 * @file    key.h
 * @brief   按键业务逻辑层头文件
 * @details 基于 multi_button 中间件实现按键事件检测与分发。
 *          本模块负责业务逻辑：按键初始化、事件回调绑定、
 *          将按键事件转发至 FSM 状态机。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-12
 */

#ifndef KEY_H
#define KEY_H

#include "key_hal.h"
#include "multi_button.h"
#include "main.h"

/**
 * @defgroup KEY_APP  按键业务逻辑层
 * @brief   按键事件检测、回调与业务分发
 * @{
 */

/**
 * @brief 按键 ID 枚举
 */
typedef enum {
    KEY_1 = 0,  /**< 按键1 */
    KEY_MAX     /**< 按键数量上限 */
} button_id_t;

/**
 * @brief  初始化按键模块
 * @details 初始化 GPIO 硬件、multi_button 按键对象并绑定事件回调
 */
void key_init(void);

/** @} */

#endif /* KEY_H */
