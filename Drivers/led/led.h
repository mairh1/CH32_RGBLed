/**
 * @file led.h
 * @brief LED业务逻辑层头文件
 * @details 基于状态机实现LED多种显示模式的管理，包括常亮、定时关闭、
 *          无限闪烁、指定次数闪烁等。本模块负责业务逻辑，硬件操作
 *          通过led_hal.h接口完成。
 * @author Maiooo
 * @version 2.0
 * @date 2026-05-12
 *
 * This file is licensed under the terms of the WTFPL.
 */

#ifndef LED_H
#define LED_H

#include "led_hal.h"

/**
 * @defgroup LED_APP LED业务逻辑层
 * @brief LED状态机管理、定时控制与闪烁逻辑
 * @{
 */

/**
 * @brief LED数量定义
 */
#define LED_COUNT           LED_HW_COUNT

/**
 * @brief LED状态枚举
 * @details 定义单个LED在状态机中的所有可能状态
 */
typedef enum {
    LED_STATE_OFF = 0,      /**< LED关闭状态 */
    LED_STATE_ON,           /**< LED常亮状态 */
    LED_STATE_BLINKING      /**< LED闪烁状态 */
} LedState;

/**
 * @brief LED句柄结构体
 * @details 存储单个LED的状态机上下文，包括当前状态、计时器
 *          参数、自动关闭配置和闪烁控制参数
 */
typedef struct {
    LedState state;               /**< 当前状态 */
    uint32_t on_timestamp;        /**< 开启时的时间戳（10ms tick数） */
    uint32_t on_duration;         /**< 开启持续时间(ms)，仅auto_off时有效 */
    bool auto_off_enabled;        /**< 自动关闭使能标志 */
    uint32_t blink_interval;      /**< 闪烁周期(ms) */
    uint32_t blink_toggle_ts;     /**< 上次切换时间戳（10ms tick数） */
    bool blink_state;             /**< 闪烁当前亮灭状态 */
    uint16_t blink_count_target;  /**< 目标闪烁次数（0表示无限闪烁） */
    uint16_t blink_count_current; /**< 当前已完成的完整闪烁次数 */
} LedHandle;

/**
 * @brief 多LED管理器结构体
 * @details 包含所有LED的句柄数组，统一管理LED状态
 */
typedef struct {
    LedHandle leds[LED_COUNT];    /**< LED句柄数组 */
} MultiLedManager;

/** @brief LED管理器实例 */
extern MultiLedManager led_manager;

/** @brief 10ms系统时钟，需由定时器中断递增 */
extern volatile uint32_t led_system_tick;

/**
 * @brief LED软件管理器初始化
 * @details 初始化LED硬件（调用HAL层GPIO初始化），并将所有LED
 *          重置为关闭状态，清除所有计数器和标志位。
 */
void MultiLed_Init(void);

/**
 * @brief LED状态机处理函数
 * @details 需定期调用（建议每10ms一次），遍历所有LED句柄并根据
 *          当前状态执行对应逻辑：自动关闭延时判断、闪烁周期切换、
 *          闪烁计数判断等。调用HAL层接口控制硬件输出。
 */
void MultiLed_Process(void);

/**
 * @brief 点亮LED（常亮模式）
 * @details 设置LED为常亮状态，保持点亮直到调用MultiLed_Off或
 *          其他状态变更。
 * @param id LED编号
 */
void MultiLed_On(LedId id);

/**
 * @brief 熄灭LED
 * @details 将LED切换为关闭状态并熄灭硬件输出。
 * @param id LED编号
 */
void MultiLed_Off(LedId id);

/**
 * @brief 点亮LED并在指定时间后自动关闭
 * @details 设置LED为常亮状态并启动自动关闭定时器，到达
 *          duration_ms后自动熄灭。
 * @param id LED编号
 * @param duration_ms 持续时间（毫秒）
 */
void MultiLed_OnFor(LedId id, uint32_t duration_ms);

/**
 * @brief 设置LED无限闪烁
 * @details 设置LED为闪烁状态，亮灭各占半个周期，持续闪烁
 *          直到调用MultiLed_Off或状态变更。
 * @param id LED编号
 * @param period_ms 闪烁周期（毫秒）
 */
void MultiLed_Blink(LedId id, uint32_t period_ms);

/**
 * @brief 设置LED闪烁指定次数后自动熄灭
 * @details 设置LED为闪烁状态，完成指定次数的完整闪烁后
 *          自动切换为关闭状态。
 * @param id LED编号
 * @param period_ms 闪烁周期（毫秒）
 * @param times 闪烁次数（完成后自动熄灭）
 */
void MultiLed_BlinkTimes(LedId id, uint32_t period_ms, uint16_t times);

/** @} */

#endif /* LED_H */
