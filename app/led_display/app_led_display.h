/**
 * @file    app_led_display.h
 * @brief   应用层 LED 电量显示策略
 * @details 电压→LED 映射、低电闪烁、充电模式电量指示。
 *          仅负责"显示"，不操纵休眠定时器（休眠由 app_power 管理）。
 * @note    依赖：led.h, config_power.h。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef APP_LED_DISPLAY_H
#define APP_LED_DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  根据电压值获取电量等级
 * @param  voltage_mv  电池电压值（mV）
 * @retval 电量等级 1~4，分别对应 LED1（红）~ LED4（绿）
 */
uint8_t App_LedDisplay_GetPowerLevel(uint16_t voltage_mv);

/**
 * @brief  显示系统当前电量
 * @param  value       电池电压值（mV）
 * @param  blink_delay 低电量闪烁周期（ms），0 则使用默认值
 */
void App_LedDisplay_CurrentPower(uint16_t value, uint32_t blink_delay);

/**
 * @brief  充电模式下显示电池当前电量
 * @note   满电时 LED4（绿）常亮，否则仅当前等级对应颜色 LED 闪烁
 * @param  value  电池电压值（mV）
 */
void App_LedDisplay_ChargingVoltage(uint16_t value);

/**
 * @brief  重置充电显示的静态状态
 * @details 充电器断开时调用，确保下次插入充电器时显示能正确更新
 */
void App_LedDisplay_ChargingReset(void);

#ifdef __cplusplus
}
#endif
#endif /* APP_LED_DISPLAY_H */
