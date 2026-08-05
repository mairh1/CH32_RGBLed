/**
 * @file    config_feature.h
 * @version 2.1.0
 * @date    2026-07-31
 * @brief   功能裁剪总开关
 * @note    汇总 config_global.h 中的功能开关，供各模块条件编译引用。
 *          本文件仅允许宏定义。
 * @author  Maiooo
 */

#ifndef CONFIG_FEATURE_H
#define CONFIG_FEATURE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "config_global.h"

/* ═══════════════════════════════════════════════════
 *  功能裁剪总开关（映射自 config_global.h）
 *  各模块通过这些宏决定是否编译相关代码
 * ═══════════════════════════════════════════════════ */
#define FEATURE_ADC             (USE_ADC1)
#define FEATURE_SYSTEM_TICK     (USE_TIMER2)
#define FEATURE_WS2812          (USE_WS2812)
#define FEATURE_LOWPOWER        (USE_LOWPOWER)
#define FEATURE_CHARGER         (USE_CHARGER_DETECT)
#define FEATURE_INDICATOR_LED   (USE_INDICATOR_LED)

/* ═══════════════════════════════════════════════════
 *  调试日志开关
 *  APP_DEBUG=1 时启用 printf，否则编译为空操作
 * ═══════════════════════════════════════════════════ */
#if APP_DEBUG
#define APP_LOG(fmt, ...)       printf((fmt), ##__VA_ARGS__)
#else
#define APP_LOG(fmt, ...)       ((void)0)
#endif

#ifdef __cplusplus
}
#endif
#endif /* CONFIG_FEATURE_H */
