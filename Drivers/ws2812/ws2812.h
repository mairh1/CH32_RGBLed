/**
 * @file    ws2812.h
 * @brief   WS2812 LED 驱动头文件
 * @version 1.0
 * @date    2026-02-05
 */

#ifndef WS2812_H
#define WS2812_H

#include "ch32l103.h"
#include "debug.h"

/** @brief HSV 颜色结构体 */
typedef struct {
    uint16_t hue;       /**< 色相 (0-360) */
    uint8_t saturation; /**< 饱和度 (0-255) */
    uint8_t value;      /**< 亮度 (0-255) */
} hsv_color_t;

/** @brief RGB 颜色结构体 */
typedef struct {
    uint8_t r;  /**< 红色分量 (0-255) */
    uint8_t g;  /**< 绿色分量 (0-255) */
    uint8_t b;  /**< 蓝色分量 (0-255) */
} rgb_color_t;

#ifndef WS2812_NUM_LEDS
#define WS2812_NUM_LEDS        8
#endif

/** @brief WS2812 时序参数 (800kHz PWM) */
#define WS2812_T0H_CYCLES     3
#define WS2812_T1H_CYCLES     7
#define WS2812_TOTAL_CYCLES   10

/** @brief 缓冲区长度计算 */
#define WS2812_RESET_CYCLES   60
#define WS2812_BITS_PER_LED   24
#define WS2812_BUF_SIZE       ((WS2812_NUM_LEDS * WS2812_BITS_PER_LED) + WS2812_RESET_CYCLES)

/** @brief HSV 色相盘 */
#define HSV_H_RED       (0)
#define HSV_H_ORANGE    (30)
#define HSV_H_YELLOW    (60)
#define HSV_H_GREEN     (120)
#define HSV_H_CYAN      (180)
#define HSV_H_BLUE      (240)
#define HSV_H_PURPLE    (270)
#define HSV_H_PINK      (330)
#define HSV_H_MAGENTA   (300)

/**
 * @brief  WS2812 驱动初始化
 */
void ws2812_init(void);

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
 * @brief  单个 LED 亮度从零渐变到目标值
 * @param  index      LED 索引
 * @param  target_hsv 目标 HSV 颜色
 * @param  steps      渐变步数
 * @param  delay_ms   每步延时
 */
void ws2812_led_brightness_fade_in(uint16_t index, hsv_color_t target_hsv,
                                   uint16_t steps, uint16_t delay_ms);

/**
 * @brief  LED 灯串亮度从零渐变到目标值
 * @param  target_hsv  目标 HSV 颜色
 * @param  steps       渐变步数
 * @param  delay_ms    每步延时（毫秒）
 */
void ws2812_brightness_fade_in(hsv_color_t target_hsv, uint16_t steps, uint16_t delay_ms);

/**
 * @brief  LED 灯串亮度渐变熄灭
 * @param  steps     渐变步数
 * @param  delay_ms  每步延时（毫秒）
 */
void ws2812_fade_out(uint16_t steps, uint16_t delay_ms);

/**
 * @brief  渐变设置所有 LED 的颜色
 * @param  target_hsv  目标 HSV 颜色
 * @param  steps       渐变步数
 * @param  delay_ms    每步延时（毫秒）
 */
void ws2812_fade_to_color(hsv_color_t target_hsv, uint16_t steps, uint16_t delay_ms);

/**
 * @brief  更新 LED 显示
 */
void ws2812_update(void);

/**
 * @brief  获取 LED 数量
 * @return LED 数量
 */
uint16_t ws2812_get_num_leds(void);

/**
 * @brief  获取单个 LED 的 HSV 颜色
 * @param  index  LED 索引
 * @param  hsv    HSV 颜色指针（输出）
 */
void ws2812_get_hsv(uint16_t index, hsv_color_t *hsv);

/**
 * @brief  设置单个 LED 的 RGB 颜色
 * @param  index  LED 索引
 * @param  rgb    RGB 颜色值
 */
void ws2812_set_rgb(uint16_t index, rgb_color_t rgb);

/**
 * @brief  设置所有 LED 的 RGB 颜色
 * @param  rgb  RGB 颜色值
 */
void ws2812_set_all_rgb(rgb_color_t rgb);

/**
 * @brief  获取 DMA 传输缓冲区指针
 * @return 缓冲区指针
 */
uint16_t* ws2812_get_buffer(void);

/**
 * @brief  通知 DMA 传输完成
 */
void ws2812_notify_dma_complete(void);

/**
 * @brief  WS2812 电源开启时序
 */
void ws2812_power_on_sequence(void);

/**
 * @brief  WS2812 电源关闭时序
 */
void ws2812_power_off_sequence(void);

#endif /* WS2812_H */
