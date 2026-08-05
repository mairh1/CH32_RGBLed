/**
 * @file    app_charging.h
 * @brief   应用层充电业务
 * @details 充电器插入/移除状态检测、FSM 事件分发、LED 充电显示编排、
 *          定时触发 ADC 电池采样。
 * @note    依赖：app_state.h, app_fsm.h, app_led_display.h, charg.h, led.h, adc.h。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#ifndef APP_CHARGING_H
#define APP_CHARGING_H

#ifdef __cplusplus
extern "C" {
#endif

#include "app_state.h"

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  检查充电状态并处理相关事件
 * @details 每个主循环周期调用一次。检测充电器插入/移除并分发 FSM 事件，
 *          充电期间周期采样电压并更新充电显示
 */
void App_Charging_Check(void);

#ifdef __cplusplus
}
#endif
#endif /* APP_CHARGING_H */
