/**
 * @file    app_power.h
 * @brief   应用层电源管理与电池策略
 * @details 负责休眠定时器、STOP 模式进入/唤醒编排、电池电压周期采样
 *          与低电保护策略。
 * @note    依赖：app_state.h, config_power.h, pwr.h, adc.h 等。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef APP_POWER_H
#define APP_POWER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "app_state.h"

/** @brief 低电压检查结果 */
typedef enum {
    APP_POWER_CHECK_OK = 0,
    APP_POWER_CHECK_LOW_BATTERY,
    APP_POWER_CHECK_ADC_ERROR
} app_power_check_status_t;

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  上电电池自检
 * @details 重复采样 N 次电池电压并打印
 */
void App_Power_SelfTest(void);

/**
 * @brief  检测低压状态，电压不足则进入休眠等待
 * @retval APP_POWER_CHECK_OK 电压正常
 * @retval APP_POWER_CHECK_LOW_BATTERY 电压过低，已进入休眠等待
 * @retval APP_POWER_CHECK_ADC_ERROR ADC 采样失败，已切换至错误状态
 */
app_power_check_status_t App_Power_CheckLowBatterySleep(void);

/**
 * @brief  ACTIVE 状态电池电压周期性检测
 * @details 以 1 秒间隔采样，低于阈值则关闭 WS2812 并返回 IDLE
 */
void App_Power_ActiveBatteryCheck(void);

/**
 * @brief  进入 STOP 休眠模式（应用层编排）
 * @details 根据系统状态管理休眠计时器，超时后关闭外设并调用
 *          pwr_enter_stop_hw() 进入 STOP
 */
void App_Power_EnterStop(void);

/**
 * @brief  休眠唤醒恢复（应用层编排）
 * @details 若唤醒标志置位则恢复 EXTI、重新初始化外设
 */
void App_Power_WakeCallback(void);

#ifdef __cplusplus
}
#endif
#endif /* APP_POWER_H */
