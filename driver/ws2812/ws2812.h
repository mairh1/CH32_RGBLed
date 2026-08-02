/**
 * @file    ws2812.h
 * @brief   WS2812 LED 驱动头文件
 * @details 基于 TIM1 PWM + DMA 驱动 WS2812 LED 灯串。提供 HSV 颜色设置、
 *          帧刷新与电源控制接口。
 * @note    依赖：ch32l103.h, debug.h。不依赖任何 app/ 层头文件。
 *          DMA 缓冲区与完成通知接口在 _ws2812_priv.h 中，仅供本驱动内部使用。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef WS2812_H
#define WS2812_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"
#include "debug.h"
#include <stdint.h>

/* ═══════════════════════════════════════════════════
 *  颜色类型
 * ═══════════════════════════════════════════════════ */
/** @brief HSV 颜色结构体 */
typedef struct {
    uint16_t hue;       /**< 色相 (0-360) */
    uint8_t saturation; /**< 饱和度 (0-255) */
    uint8_t value;      /**< 亮度 (0-255) */
} hsv_color_t;

/** @brief WS2812 操作状态 */
typedef enum {
    WS2812_STATUS_OK = 0,
    WS2812_STATUS_DMA_TIMEOUT
} ws2812_status_t;

/* ═══════════════════════════════════════════════════
 *  时序与缓冲区参数（800kHz PWM）
 * ═══════════════════════════════════════════════════ */
#ifndef WS2812_NUM_LEDS
#define WS2812_NUM_LEDS        8       /**< LED 数量 */
#endif

#define WS2812_T0H_CYCLES      3       /**< T0H 高电平周期数 */
#define WS2812_T1H_CYCLES      7       /**< T1H 高电平周期数 */
#define WS2812_TOTAL_CYCLES    10      /**< 每比特总周期数（1.25us） */
#define WS2812_RESET_CYCLES    60      /**< 复位/锁存周期数（>=50us） */
#define WS2812_BITS_PER_LED    24      /**< 每 LED 比特数（GRB） */
#define WS2812_BUF_SIZE        ((WS2812_NUM_LEDS * WS2812_BITS_PER_LED) + WS2812_RESET_CYCLES)

/* ═══════════════════════════════════════════════════
 *  HSV 色相盘常量
 * ═══════════════════════════════════════════════════ */
#define HSV_H_RED              (0)
#define HSV_H_ORANGE           (30)
#define HSV_H_GOLD             (43)
#define HSV_H_YELLOW           (60)
#define HSV_H_GREEN            (120)
#define HSV_H_CYAN             (180)
#define HSV_H_BLUE             (240)
#define HSV_H_PURPLE           (270)
#define HSV_H_PINK             (330)
#define HSV_H_MAGENTA          (300)

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  WS2812 驱动初始化
 * @details 初始化 GPIO、TIM1 PWM、DMA，并清空显示
 * @retval WS2812_STATUS_OK 初始化成功
 * @retval WS2812_STATUS_DMA_TIMEOUT DMA 等待超时，灯串电源已关闭
 */
ws2812_status_t ws2812_init(void);

/**
 * @brief  设置单个 LED 的 HSV 颜色
 * @param  index  LED 索引
 * @param  hsv    HSV 颜色值
 */
void ws2812_set_hsv(uint16_t index, hsv_color_t hsv);

/**
 * @brief  设置所有 LED 的 HSV 颜色
 * @param  hsv  HSV 颜色值
 */
void ws2812_set_all_hsv(hsv_color_t hsv);

/**
 * @brief  清除所有 LED（关闭）
 */
void ws2812_clear_all(void);

/**
 * @brief  更新 LED 显示
 * @details 将内存中的颜色数据转换并发送到 LED 灯带（有界等待上一帧 DMA 完成）
 * @retval WS2812_STATUS_OK 已启动新一帧传输
 * @retval WS2812_STATUS_DMA_TIMEOUT DMA 等待超时，TIM/DMA 与灯串电源已关闭
 */
ws2812_status_t ws2812_update(void);

/**
 * @brief  获取 LED 数量
 * @retval LED 数量
 */
uint16_t ws2812_get_num_leds(void);

/**
 * @brief  获取单个 LED 的 HSV 颜色
 * @param  index  LED 索引
 * @param  hsv    HSV 颜色指针（输出）
 */
void ws2812_get_hsv(uint16_t index, hsv_color_t *hsv);

/**
 * @brief  WS2812 电源开启时序
 */
void ws2812_power_on_sequence(void);

/**
 * @brief  WS2812 电源关闭时序
 */
void ws2812_power_off_sequence(void);

#ifdef __cplusplus
}
#endif
#endif /* WS2812_H */
