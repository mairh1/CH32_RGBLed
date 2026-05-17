/**
 * @file ws2812_effects.h
 * @brief WS2812 LED特效控制头文件
 * @version 2.0
 * @date 2026-03-28
 */

#ifndef WS2812_EFFECTS_H
#define WS2812_EFFECTS_H

#include "ws2812.h"

#define WS2812_EFFECT_FADE_STEPS  10   /**< 渐变退出总步数，可调 */

/* 特效类型定义 ----------------------------------------------------------*/
typedef enum {
    EFFECT_NONE = 0,        /**< 无特效 */
    EFFECT_STATIC,          /**< 静态颜色 */
    EFFECT_BREATHING,       /**< 呼吸灯效果 */
    EFFECT_RAINBOW,         /**< 彩虹渐变 */
    EFFECT_CHASE,           /**< 追逐效果 */
    EFFECT_RANDOM_BLINK,    /**< 随机闪烁 */
    EFFECT_WAVE,            /**< 波浪特效 */
    EFFECT_SEQUENTIAL_FADEIN,  /**< 逐个渐变点亮 */
    EFFECT_WAVE_FADEIN,     /**< 波浪式点亮 */
    EFFECT_MAX
} EffectType_t;

/* 特效参数结构体 --------------------------------------------------------*/
typedef struct {
    EffectType_t type;      /**< 特效类型 */
    HSVColor_t color;       /**< 主色调 */
    uint16_t speed;         /**< 速度参数 (ms/步) */
    uint16_t steps;         /**< 渐变步数 */
    uint8_t intensity;      /**< 强度/亮度 (0-255) */
    uint8_t param1;         /**< 通用参数1 */
    uint8_t param2;         /**< 通用参数2 */
} EffectParams_t;

/* 特效状态结构体 --------------------------------------------------------*/
typedef struct {
    EffectType_t current_effect;    /**< 当前特效 */
    uint32_t last_update_tick;      /**< 上次更新时间戳 */
    uint16_t current_step;          /**< 当前步骤 */
    uint8_t is_running;             /**< 运行状态标志 */
    uint8_t direction;              /**< 方向标志 (用于追逐等效果) */
    uint16_t position;              /**< 位置参数 */
    HSVColor_t current_colors[WS2812_NUM_LEDS]; /**< 当前颜色状态 */

    /* --- 渐变退出机制 --- */
    uint8_t      fade_out_active;                      /**< 渐变退出进行中标志 */
    HSVColor_t   fade_start_colors[WS2812_NUM_LEDS];   /**< 渐变退出起始颜色 */
    uint16_t     fade_out_step;                         /**< 渐变退出当前步数 */
    EffectParams_t pending_effect;                      /**< 等待启动的新特效参数 */
    uint8_t      pending_effect_active;                 /**< 有待启动特效标志 */
} EffectState_t;

/* 特效控制函数 ----------------------------------------------------------*/

/**
 * @brief 特效系统初始化
 * @details 初始化定时器和状态变量
 */
void WS2812_Effects_Init(void);

/**
 * @brief 10ms定时中断处理函数
 * @details 在定时器中断中调用，更新特效时间基准
 */
void WS2812_Effects_TimerISR(void);

/**
 * @brief 开始/更新特效
 * @details 非阻塞式特效更新，应在主循环中定期调用
 */
void WS2812_Effects_Update(void);

/**
 * @brief 设置特效参数并开始特效
 * @param params 特效参数
 */
void WS2812_Effects_Start(EffectParams_t params);

/**
 * @brief 立即停止当前特效
 */
void WS2812_Effects_Stop(void);

/**
 * @brief 获取当前特效状态
 * @return 特效状态指针
 */
EffectState_t* WS2812_Effects_GetState(void);

/**
 * @brief 暂停/恢复特效
 * @param pause 1:暂停, 0:恢复
 */
void WS2812_Effects_Pause(uint8_t pause);

#endif /* WS2812_EFFECTS_H */
