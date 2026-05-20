/**
 * @file ws2812.h
 * @brief WS2812 LED驱动头文件
 * @version 1.0
 * @date 2026-02-05
 * 
 * @copyright Copyright (c) 2026
 */

#ifndef WS2812_H
#define WS2812_H

#include "ch32l103.h"
#include "debug.h"

/* HSV颜色结构 ----------------------------------------------------------*/

/**
 * @brief HSV颜色结构体
 * @details 使用HSV颜色空间，便于特效实现
 */
typedef struct {
    uint16_t hue;       /**< 色相 (0-360) */
    uint8_t saturation; /**< 饱和度 (0-255) */
    uint8_t value;      /**< 亮度 (0-255) */
} HSVColor_t;

/**
 * @brief RGB颜色结构体
 */
typedef struct {
    uint8_t r;  /**< 红色分量 (0-255) */
    uint8_t g;  /**< 绿色分量 (0-255) */
    uint8_t b;  /**< 蓝色分量 (0-255) */
} RGBColor_t;


/* 私有宏定义 ------------------------------------------------------------*/

#ifndef WS2812_NUM_LEDS
#define WS2812_NUM_LEDS        8           /**< LED数量 */
#endif

/** 
 * @brief WS2812时序参数 (800kHz PWM)
 * @note 基于8MHz时钟频率
 */
#define WS2812_T0H_CYCLES     3   /**< 0码高电平时间 (0.4us @ 8MHz) */
#define WS2812_T1H_CYCLES     7   /**< 1码高电平时间 (0.8us @ 8MHz) */
#define WS2812_TOTAL_CYCLES   10  /**< 总周期时间 (1.25us @ 8MHz) */

/** 缓冲区长度计算 */
#define WS2812_RESET_CYCLES   60  /**< RESET信号长度 (50us @ 8MHz) */
#define WS2812_BITS_PER_LED   24  /**< 每个LED的位数 (8bit * 3通道) */
#define WS2812_BUF_SIZE       ((WS2812_NUM_LEDS * WS2812_BITS_PER_LED) + WS2812_RESET_CYCLES)

/** HSV色相盘 */
#define HSV_H_RED       (0)      // 红色
#define HSV_H_ORANGE    (30)     // 橙色
#define HSV_H_YELLOW    (60)     // 黄色
#define HSV_H_GREEN     (120)    // 绿色
#define HSV_H_CYAN      (180)    // 青色
#define HSV_H_BLUE      (240)    // 蓝色
#define HSV_H_PURPLE    (270)    // 紫色
#define HSV_H_PINK      (330)    // 粉红色
#define HSV_H_MAGENTA   (300)    // 品红色

/* 驱动函数接口 ----------------------------------------------------------*/

/**
 * @brief WS2812驱动初始化
 * @details 初始化定时器和DMA，配置PWM输出
 */
void WS2812_Init(void);

/**
 * @brief 设置单个LED的HSV颜色
 * @details 将HSV颜色转换为RGB并设置到指定LED
 * 
 * @param index LED索引 (0 ~ WS2812_NUM_LEDS-1)
 * @param hsv HSV颜色值
 */
void WS2812_SetHSV(uint16_t index, HSVColor_t hsv);

/**
 * @brief 设置所有LED的HSV颜色
 * @details 将所有LED设置为相同的HSV颜色
 * 
 * @param hsv HSV颜色值
 */
void WS2812_SetAllHSV(HSVColor_t hsv);

/**
 * @brief 清除所有LED（关闭）
 */
void WS2812_ClearAll(void);

/**
 * @brief 单个LED亮度从零渐变到目标值
 * 
 * @param index LED索引
 * @param target_hsv 目标HSV颜色
 * @param steps 渐变步数
 * @param delay_ms 每步延时
 */
void WS2812_LED_BrightnessFadeIn(uint16_t index, HSVColor_t target_hsv, 
                                  uint16_t steps, uint16_t delay_ms);

/**
 * @brief LED灯串亮度从零渐变到目标值
 * @details 所有LED从熄灭状态逐渐变亮到指定的HSV颜色
 * 
 * @param target_hsv 目标HSV颜色（包含目标亮度）
 * @param steps 渐变步数（越多越平滑）
 * @param delay_ms 每步延时（毫秒）
 */
void WS2812_BrightnessFadeIn(HSVColor_t target_hsv, uint16_t steps, uint16_t delay_ms);

/**
 * @brief LED灯串亮度渐变熄灭
 * @details 从当前LED灯串的亮度缓慢变暗直至熄灭
 * 
 * @param steps 渐变步数（越大渐变越平滑）
 * @param delay_ms 每步延时（毫秒）
 */
void WS2812_FadeOut(uint16_t steps, uint16_t delay_ms);

/**
 * @brief 渐变设置所有LED的颜色
 * @details 从当前颜色渐变到目标颜色
 * 
 * @param target_hsv 目标HSV颜色
 * @param steps 渐变步数
 * @param delay_ms 每步延时（毫秒）
 */
void WS2812_FadeToColor(HSVColor_t target_hsv, uint16_t steps, uint16_t delay_ms);

/**
 * @brief 更新LED显示
 * @details 将内存中的颜色数据发送到LED灯带
 */
void WS2812_Update(void);

/**
 * @brief 获取LED数量
 * 
 * @return LED数量
 */
uint16_t WS2812_GetNumLeds(void);

/**
 * @brief 获取单个LED的HSV颜色
 *
 * @param index LED索引 (0 ~ WS2812_NUM_LEDS-1)
 * @param hsv HSV颜色指针（输出）
 */
void WS2812_GetHSV(uint16_t index, HSVColor_t *hsv);

/**
 * @brief 设置单个LED的RGB颜色
 * 
 * @param index LED索引 (0 ~ WS2812_NUM_LEDS-1)
 * @param rgb RGB颜色值
 */
void WS2812_SetRGB(uint16_t index, RGBColor_t rgb);

/**
 * @brief 设置所有LED的RGB颜色
 * 
 * @param rgb RGB颜色值
 */
void WS2812_SetAllRGB(RGBColor_t rgb);

/**
 * @brief 获取DMA传输缓冲区指针
 * @note 供HAL层使用
 * 
 * @return 缓冲区指针
 */
uint16_t* WS2812_GetBuffer(void);

/**
 * @brief 通知DMA传输完成
 * @note 供HAL层DMA中断中调用
 */
void WS2812_NotifyDmaComplete(void);

/* 电源时序控制 ----------------------------------------------------------*/

/**
 * @brief  WS2812 电源开启时序
 * @details 打开 DCDC 电源后等待电压稳定
 */
void ws2812_power_on_sequence(void);

/**
 * @brief  WS2812 电源关闭时序
 * @details 先停止特效，再关闭 DCDC 电源
 */
void ws2812_power_off_sequence(void);

#endif /* WS2812_H */
