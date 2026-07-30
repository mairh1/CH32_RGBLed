/**
 * @file    config_power.h
 * @version v1.0.0
 * @date    2026-06-23
 * @brief   电源管理与电池阈值配置宏
 * @note    集中管理系统级电源/电池相关常量。各驱动私有阈值（如 ADC
 *          参考电压、WS2812 时序周期）保留在各自驱动头文件中。
 * @author  Maiooo
 */

#ifndef CONFIG_POWER_H
#define CONFIG_POWER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ═══════════════════════════════════════════════════
 *  休眠定时器
 *  SYSTEM_TICK_MS=10ms × SLEEP_TIMER = 总休眠等待时间
 *  SLEEP_TIMER = 1000 → 10ms × 1000 = 10秒无操作后进入 STOP
 * ═══════════════════════════════════════════════════ */
#define SLEEP_TIMER                 (10UL * 100UL)   /**< 10秒休眠阈值（10ms × 1000） */

/* ═══════════════════════════════════════════════════
 *  电池电压阈值（单位：mV）
 *  电池电压经 2:1 分压后由 ADC 采样，软件 ×2 还原
 * ═══════════════════════════════════════════════════ */
#define ADC_SHUTDOWN_VOLTAGE_MV     1000U   /**< 关机电压：低于此值强制休眠 */

#define LOW_BATTERY_THRESHOLD_MV    3300U   /**< 低电告警阈值 */
#define ACTIVE_BAT_LOW_THRESHOLD_MV 3300U   /**< ACTIVE 状态下电压低于此值自动关 WS2812 */

/* 电量等级映射（点亮 LED 数量阈值） */
#define VOLTAGE_LEVEL_1_MV          3500U   /**< <  3.5V → 1 颗 LED */
#define VOLTAGE_LEVEL_2_MV          3800U   /**< <  3.8V → 2 颗 LED */
#define VOLTAGE_LEVEL_3_MV          4000U   /**< <  4.0V → 3 颗 LED */
#define VOLTAGE_LEVEL_4_MV          4100U   /**< ≥ 4.1V → 4 颗 LED（充电满） */

/* ═══════════════════════════════════════════════════
 *  电量显示参数
 * ═══════════════════════════════════════════════════ */
#define POWER_DISPLAY_DURATION_MS   5000U   /**< 电量显示持续 5 秒 */
#define LOW_BATTERY_BLINK_PERIOD_MS 500U   /**< 低电闪烁周期 0.5 秒 */
#define CHARGE_BLINK_PERIOD_MS     2000U  /**< 充电中电量指示灯闪烁周期 2 秒 */
#define LOW_BATTERY_BLINK_COUNT     5U      /**< 低电闪烁 5 次 */

/* ═══════════════════════════════════════════════════
 *  上电自检 / ACTIVE 周期采样
 * ═══════════════════════════════════════════════════ */
#define LOW_BATTERY_SAMPLE_CNT      3U      /**< 上电电压重复采样次数 */
#define ACTIVE_BAT_CHECK_TICKS      100U    /**< ACTIVE 状态采样间隔（100 tick = 1 秒） */

/* ═══════════════════════════════════════════════════
 *  充电采样
 *  充电期间每 CHARG_TICK_THRESHOLD 个心跳（10ms）触发一次 ADC
 * ═══════════════════════════════════════════════════ */
#define CHARG_TICK_THRESHOLD        100U    /**< 充电采样间隔 100 tick ≈ 1 秒 */

#ifdef __cplusplus
}
#endif
#endif /* CONFIG_POWER_H */
