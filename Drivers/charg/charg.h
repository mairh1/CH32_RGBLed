/**
 * @file    charg.h
 * @brief   充电检测业务逻辑层头文件
 * @details 基于充电检测 HAL 层（charg_hal.h）的上层业务接口
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 */

#ifndef CHARG_H
#define CHARG_H

#include "charg_hal.h"

/** @brief Tick 计数阈值（约1秒触发一次 ADC 采样） */
#define CHARG_TICK_THRESHOLD    100U

/**
 * @brief  充电状态结构体
 */
typedef struct
{
    FlagStatus state;       /**< 充电状态：SET-已插入, RESET-已移除 */
    FlagStatus tick_flag;   /**< ADC 采样使能标志 */
    uint32_t   tick_cnt;    /**< Tick 计数器 */
} charg_t;

/** @brief 充电检测全局实例 */
extern charg_t charg;

/**
 * @brief  检查充电状态并处理相关事件
 * @details 每个主循环周期调用一次
 */
void charg_check_state(void);

#endif /* CHARG_H */
