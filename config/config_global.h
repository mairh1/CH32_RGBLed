/**
 * @file    config_global.h
 * @version v1.0.0
 * @date    2026-06-23
 * @brief   全局配置宏（编译开关、版本号、通用宏）
 * @note    本文件仅允许宏与类型定义，禁止函数或变量定义
 * @author  Maiooo
 */

#ifndef CONFIG_GLOBAL_H
#define CONFIG_GLOBAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ═══════════════════════════════════════════════════
 *  构建模式
 * ═══════════════════════════════════════════════════ */
#ifndef DEBUG
#define DEBUG               1   /**< 1=调试模式（启用 printf）, 0=发布模式 */
#endif

/* ═══════════════════════════════════════════════════
 *  芯片型号
 * ═══════════════════════════════════════════════════ */
#define CHIP_CH32L103       1   /**< 目标芯片：CH32L103F8U6 */

/* ═══════════════════════════════════════════════════
 *  功能裁剪开关
 *  ── 由 config_feature.h 汇总，此处保留核心开关
 * ═══════════════════════════════════════════════════ */
#define USE_ADC1            1   /**< 电池电压采样 */
#define USE_TIMER2          1   /**< 系统 10ms 心跳 */
#define USE_WS2812          1   /**< WS2812 LED 灯串 */
#define USE_LOWPOWER        1   /**< STOP 模式低功耗 */
#define USE_CHARGER_DETECT  1   /**< 充电器插入/移除检测 */
#define USE_INDICATOR_LED   1   /**< 4 颗指示 LED 电量条 */

/* ═══════════════════════════════════════════════════
 *  固件版本号
 * ═══════════════════════════════════════════════════ */
#define FW_VERSION_MAJOR    2
#define FW_VERSION_MINOR    0
#define FW_VERSION_PATCH    0
#define FW_BUILD_DATE       "20260623"

/* ═══════════════════════════════════════════════════
 *  通用宏
 * ═══════════════════════════════════════════════════ */
#define ARRAY_SIZE(arr)     (sizeof(arr) / sizeof((arr)[0]))   /**< 数组元素数 */
#define ALIGN_4BYTES        __attribute__((aligned(4)))         /**< 4 字节对齐（DMA 缓冲区） */
#define WEAK                __attribute__((weak))               /**< 弱符号 */

#ifdef __cplusplus
}
#endif
#endif /* CONFIG_GLOBAL_H */
