/**
 * @file    ws2812_effects.h
 * @brief   WS2812 LED 特效控制头文件
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#ifndef WS2812_EFFECTS_H
#define WS2812_EFFECTS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ws2812.h"

#define WS2812_EFFECT_FADE_STEPS  10

/** @brief 特效类型定义 */
typedef enum {
    EFFECT_NONE = 0,            /**< 无特效 */
    EFFECT_STATIC,              /**< 静态颜色 */
    EFFECT_BREATHING,           /**< 呼吸灯效果 */
    EFFECT_RAINBOW,             /**< 彩虹渐变 */
    EFFECT_RANDOM_BLINK,        /**< 随机闪烁 */
    EFFECT_HEARTBEAT,           /**< 心跳效果 */
    EFFECT_WAVE,                /**< 波浪特效 */
    EFFECT_SEQUENTIAL_FADEIN,   /**< 逐个渐变点亮 */
    EFFECT_WAVE_FADEIN,         /**< 波浪式点亮 */
    EFFECT_MAX
} effect_type_t;

/** @brief 特效参数结构体 */
typedef struct {
    effect_type_t type;     /**< 特效类型 */
    hsv_color_t color;      /**< 主色调 */
    uint16_t speed;         /**< 速度参数 (ms/步) */
    uint16_t steps;         /**< 渐变步数 */
    uint8_t intensity;      /**< 强度/亮度 (0-255) */
    uint8_t param1;         /**< 通用参数1 */
    uint8_t param2;         /**< 通用参数2 */
} effect_params_t;

/** @brief 特效状态结构体 */
typedef struct {
    effect_type_t current_effect;                   /**< 当前特效 */
    uint32_t last_update_tick;                      /**< 上次更新时间戳 */
    uint16_t current_step;                          /**< 当前步骤 */
    uint8_t is_running;                             /**< 运行状态标志 */
    uint8_t direction;                              /**< 方向标志 */
    uint16_t position;                              /**< 位置参数 */
    hsv_color_t current_colors[WS2812_NUM_LEDS];    /**< 当前颜色状态 */
    uint8_t fade_out_active;                        /**< 渐变退出进行中标志 */
    hsv_color_t fade_start_colors[WS2812_NUM_LEDS]; /**< 渐变退出起始颜色 */
    uint16_t fade_out_step;                         /**< 渐变退出当前步数 */
    effect_params_t pending_effect;                 /**< 等待启动的新特效参数 */
    uint8_t pending_effect_active;                  /**< 有待启动特效标志 */
} effect_state_t;

/**
 * @brief  特效系统初始化
 * @retval WS2812_STATUS_OK 初始化成功
 * @retval WS2812_STATUS_DMA_TIMEOUT DMA 等待超时，特效保持停用
 */
ws2812_status_t ws2812_effects_init(void);

/**
 * @brief  10ms 定时中断处理函数
 */
void ws2812_effects_timer_isr(void);

/**
 * @brief  开始/更新特效
 * @details 非阻塞式特效更新，应在主循环中定期调用
 * @retval WS2812_STATUS_OK 更新成功或本轮无需刷新
 * @retval WS2812_STATUS_DMA_TIMEOUT DMA 等待超时，特效已进入安全停用状态
 */
ws2812_status_t ws2812_effects_update(void);

/**
 * @brief  设置特效参数并开始特效
 * @param  params  特效参数
 */
void ws2812_effects_start(effect_params_t params);

/**
 * @brief  立即停止当前特效
 */
void ws2812_effects_stop(void);

/**
 * @brief  获取当前特效状态
 * @return 特效状态指针
 */
effect_state_t* ws2812_effects_get_state(void);

/**
 * @brief  暂停/恢复特效
 * @param  pause  1:暂停, 0:恢复
 */
void ws2812_effects_pause(uint8_t pause);

/**
 * @brief  调整特效亮度（增量调整，自动回绕）
 * @param  delta  亮度增量（正负均可）
 * @details 非运行态下若当前特效非空则立即刷新显示
 */
void ws2812_effects_adjust_brightness(int16_t delta);

#ifdef __cplusplus
}
#endif
#endif /* WS2812_EFFECTS_H */
