/**
 * @file ws2812_effects.c
 * @brief WS2812 LED特效控制源文件
 * @version 1.0
 * @date 2026-03-28
 */

#include "ws2812_effects.h"
#include "ws2812.h"
#include <math.h>

/* 私有变量 --------------------------------------------------------------*/
static EffectState_t effect_state = {0};  /**< 特效状态 */
static volatile uint32_t system_tick = 0; /**< 系统时间戳 (10ms递增) */
static uint8_t effects_initialized = 0;   /**< 初始化标志 */
static uint32_t random_seed = 0xACE1;     /**< 初始种子，可任意非零值 */
/* 私有函数声明 ----------------------------------------------------------*/
static void ResetEffectState(void);
static void Effect_ProcessFadeOut(void);
static uint8_t IsAnyLEDOn(void);

static void Effect_StaticColor(void);
static void Effect_Breathing(void);
static void Effect_Rainbow(void);
static void Effect_Chase(void);
static void Effect_RandomBlink(void);
static void Effect_Wave(void);
static void Effect_SequentialFadeIn(void);
static void Effect_WaveFadeIn(void);

/**
 * @brief 简单的32位伪随机数生成器 (LFSR)
 * @return 32位随机数
 */
static uint32_t SimpleRandom(void)
{
    // 32-bit Galois LFSR
    random_seed = (random_seed >> 1) ^ (-(random_seed & 1u) & 0xD0000001u);
    return random_seed;
}

/**
 * @brief 特效系统初始化
 */
void WS2812_Effects_Init(void)
{
    if (effects_initialized) return;

    /* 初始化状态 */
    ResetEffectState();
    system_tick = 0;

    /* 确保WS2812驱动已初始化 */
    WS2812_Init();

    effects_initialized = 1;
}

/**
 * @brief 重置特效状态
 */
static void ResetEffectState(void)
{
    effect_state.current_effect = EFFECT_NONE;
    effect_state.last_update_tick = 0;
    effect_state.current_step = 0;
    effect_state.is_running = 0;
    effect_state.direction = 0;
    effect_state.position = 0;

    /* 清空当前颜色状态 */
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) 
    {
        effect_state.current_colors[i].hue = 0;
        effect_state.current_colors[i].saturation = 0;
        effect_state.current_colors[i].value = 0;
    }

    /* 新增 */
    effect_state.fade_out_active = 0;
    effect_state.fade_out_step = 0;
    effect_state.pending_effect_active = 0;
}

/**
 * @brief 10ms定时中断处理函数
 */
void WS2812_Effects_TimerISR(void)
{
    system_tick += 10;  // 每10ms增加10
}

/**
 * @brief 非阻塞式特效更新
 */
void WS2812_Effects_Update(void)
{
    /* ====== 渐变退出优先处理 ====== */
    if (effect_state.fade_out_active)
    {
        if ((system_tick - effect_state.last_update_tick) >= 20)  // 20ms步进
        {
            effect_state.last_update_tick = system_tick;
            Effect_ProcessFadeOut();
            WS2812_Update();
        }
        return;  // 渐变退出期间不处理其他特效
    }

    if (!effects_initialized || !effect_state.is_running) 
        return;

    /* 检查是否到达更新时间 */
    uint16_t update_interval = 10;  // 默认10ms更新一次

    // 根据特效类型调整更新间隔
    switch (effect_state.current_effect) 
    {
        case EFFECT_BREATHING:
        case EFFECT_RAINBOW:
            update_interval = 10;  // 10ms更新
            break;
        case EFFECT_CHASE:
            update_interval = 50;  // 50ms更新（追逐效果慢一些）
            break;
        case EFFECT_RANDOM_BLINK:
            update_interval = 100; // 100ms更新（闪烁效果）
            break;
        case EFFECT_WAVE:
            update_interval = 35;  // 35ms更新（波浪效果适中速度）
            break;

        case EFFECT_SEQUENTIAL_FADEIN:
            update_interval = 1;  // 1ms更新一次，控制渐变速度
            break;

        case EFFECT_WAVE_FADEIN:
            update_interval = 1;  // 11ms更新，流畅且不卡顿
            break;

        default:
            update_interval = 10;
            break;
    }

    if ((system_tick - effect_state.last_update_tick) >= update_interval) {
        effect_state.last_update_tick = system_tick;

        /* 根据当前特效类型调用相应处理函数 */
        switch (effect_state.current_effect) 
        {
            case EFFECT_STATIC:
                Effect_StaticColor();
                break;

            case EFFECT_BREATHING:
                Effect_Breathing();
                break;

            case EFFECT_RAINBOW:
                Effect_Rainbow();
                break;

            case EFFECT_CHASE:
                Effect_Chase();
                break;

            case EFFECT_RANDOM_BLINK:
                Effect_RandomBlink();
                break;

            case EFFECT_WAVE:
                Effect_Wave();
                break;

            case EFFECT_SEQUENTIAL_FADEIN:
                Effect_SequentialFadeIn();
                break; 
            
            case EFFECT_WAVE_FADEIN:
                Effect_WaveFadeIn();
                break;
                            
            default:
                effect_state.is_running = 0;
                break;
        }

        /* 更新WS2812显示 */
        WS2812_Update();
    }
}

/**
 * @brief 开始/更新特效
 */
void WS2812_Effects_Start(EffectParams_t params)
{
    /* 判断是否需要渐变退出 */
    uint8_t need_fadeout = 0;

    if (effect_state.is_running || effect_state.fade_out_active)
    {
        /* 特效正在运行或正在渐变退出中 */
        need_fadeout = 1;
    }
    else if (IsAnyLEDOn())
    {
        /* 特效已停止但LED仍亮着（如WAVE_FADEIN完成后自动停止） */
        need_fadeout = 1;
    }

    if (need_fadeout)
    {
        /* 保存当前每个LED的实际显示颜色作为渐变起点 */
        for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
            WS2812_GetHSV(i, &effect_state.fade_start_colors[i]);

        effect_state.fade_out_active       = 1;
        effect_state.fade_out_step         = 0;
        effect_state.pending_effect        = params;
        effect_state.pending_effect_active = 1;
        effect_state.is_running            = 0;
        return;
    }

    /* 全部熄灭 → 直接启动 */
    effect_state.current_effect   = params.type;
    effect_state.last_update_tick = system_tick;
    effect_state.current_step     = 0;
    effect_state.direction        = 0;
    effect_state.position         = 0;
    effect_state.is_running       = 1;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
        effect_state.current_colors[i] = params.color;

    WS2812_Effects_Update();
}

//用实际LED状态判断
// void WS2812_Effects_Start(EffectParams_t params)
// {
//     /* 有特效正在运行 或 LED仍然亮着 → 先渐变退出 */
//     if (effect_state.is_running || effect_state.fade_out_active || IsAnyLEDOn())
//     {
//         /* 保存当前每个LED的实际显示颜色作为渐变起点 */
//         for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
//             WS2812_GetHSV(i, &effect_state.fade_start_colors[i]);

//         effect_state.fade_out_active       = 1;
//         effect_state.fade_out_step         = 0;
//         effect_state.pending_effect        = params;
//         effect_state.pending_effect_active = 1;
//         effect_state.is_running            = 0;
//         return;
//     }

//     /* 全部熄灭 → 直接启动 */
//     effect_state.current_effect   = params.type;
//     effect_state.last_update_tick = system_tick;
//     effect_state.current_step     = 0;
//     effect_state.direction        = 0;
//     effect_state.position         = 0;
//     effect_state.is_running       = 1;

//     for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
//         effect_state.current_colors[i] = params.color;

//     WS2812_Effects_Update();
// }



/**
 * @brief 立即停止当前特效
 */
void WS2812_Effects_Stop(void)
{
    effect_state.is_running = 0;
    ResetEffectState();
    WS2812_ClearAll();
    WS2812_Update();
}

/**
 * @brief 获取当前特效状态
 */
EffectState_t* WS2812_Effects_GetState(void)
{
    return &effect_state;
}

/**
 * @brief 检测是否有LED处于点亮状态
 * @return 1=有点亮的LED, 0=全部熄灭
 */
static uint8_t IsAnyLEDOn(void)
{
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        HSVColor_t hsv;
        WS2812_GetHSV(i, &hsv);
        if (hsv.value > 0)
            return 1;
    }
    return 0;
}

/**
 * @brief 暂停/恢复特效
 */
void WS2812_Effects_Pause(uint8_t pause)
{
    if (pause) {
        effect_state.is_running = 0;
    } else {
        effect_state.is_running = 1;
        effect_state.last_update_tick = system_tick;
    }
}

/**
 * @brief 渐变退出处理
 * @details 将当前所有LED的亮度逐步衰减至0，完成后自动启动pending特效
 */
static void Effect_ProcessFadeOut(void)
{
    float factor = 1.0f - (float)effect_state.fade_out_step / FADE_OUT_STEPS;
    if (factor < 0.0f) factor = 0.0f;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        /* 原本就没有亮度的LED，跳过不处理 */
        if (effect_state.fade_start_colors[i].value == 0)
        {
            HSVColor_t off = {0, 0, 0};
            WS2812_SetHSV(i, off);
            continue;
        }

        HSVColor_t c = effect_state.fade_start_colors[i];
        c.value = (uint8_t)(effect_state.fade_start_colors[i].value * factor);
        WS2812_SetHSV(i, c);
    }

    effect_state.fade_out_step++;

    /* 渐变退出完成 */
    if (effect_state.fade_out_step > FADE_OUT_STEPS)
    {
        effect_state.fade_out_active = 0;
        WS2812_ClearAll();

        /* 启动等待中的新特效 */
        if (effect_state.pending_effect_active)
        {
            effect_state.pending_effect_active = 0;

            effect_state.current_effect   = effect_state.pending_effect.type;
            effect_state.last_update_tick = system_tick;
            effect_state.current_step     = 0;
            effect_state.direction        = 0;
            effect_state.position         = 0;
            effect_state.is_running       = 1;

            for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
                effect_state.current_colors[i] = effect_state.pending_effect.color;
        }
    }
}


/**
 * @brief 静态颜色特效
 */
static void Effect_StaticColor(void)
{
    /* 一次性设置所有LED为指定颜色 */
    WS2812_SetAllHSV(effect_state.current_colors[0]);
    effect_state.is_running = 0;  // 静态颜色设置后停止运行
}

/**
 * @brief 呼吸灯特效
 */
/**
 * @brief 呼吸灯特效
 */
static void Effect_Breathing(void)
{
    static const uint16_t BREATHING_STEPS = 100;  // 每个阶段的步数
    static const uint16_t TOTAL_STEPS = 2 * BREATHING_STEPS;  // 总步数（增加+减少）

    float brightness_factor;

    // 使用模运算确保步数在0到TOTAL_STEPS-1之间循环
    effect_state.current_step = (effect_state.current_step + 1) % TOTAL_STEPS;

    // 计算亮度因子：0→1→0的线性变化
    if (effect_state.current_step < BREATHING_STEPS) {
        // 增加阶段：0 → 1
        brightness_factor = (float)effect_state.current_step / BREATHING_STEPS;
    } else {
        // 减少阶段：1 → 0
        brightness_factor = 1.0f - (float)(effect_state.current_step - BREATHING_STEPS) / BREATHING_STEPS;
    }

    // 应用亮度到所有LED
    HSVColor_t color = effect_state.current_colors[0];
    color.value = (uint8_t)(color.value * brightness_factor);

    WS2812_SetAllHSV(color);
}

/**
 * @brief 彩虹渐变特效
 */
static void Effect_Rainbow(void)
{
    uint8_t i;
    for (i = 0; i < WS2812_NUM_LEDS; i++) {
        HSVColor_t color;
        // 每个LED的hue偏移不同，形成彩虹
        color.hue = (effect_state.current_colors[0].hue + i * 30 + effect_state.current_step) % 360;
        color.saturation = effect_state.current_colors[0].saturation;
        color.value = effect_state.current_colors[0].value;
        WS2812_SetHSV(i, color);
    }
    effect_state.current_step++;
}

/**
 * @brief 追逐特效
 */
static void Effect_Chase(void)
{
    /* 清空所有LED */
    WS2812_ClearAll();

    /* 设置当前位置的LED */
    HSVColor_t color = effect_state.current_colors[0];
    WS2812_SetHSV(effect_state.position, color);

    /* 更新位置 */
    if (effect_state.direction == 0) {
        /* 向右移动 */
        effect_state.position++;
        if (effect_state.position >= WS2812_NUM_LEDS - 1) {
            effect_state.direction = 1;
        }
    } else {
        /* 向左移动 */
        if (effect_state.position > 0) {
            effect_state.position--;
        } else {
            effect_state.direction = 0;
        }
    }
}

/**
 * @brief 随机闪烁特效
 */
static void Effect_RandomBlink(void)
{
    /* 为每个LED随机决定是否点亮 */
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        /* 使用更好的随机数生成 */
        uint8_t random_byte = (uint8_t)(SimpleRandom() & 0xFF); // 取低8位

        if (random_byte < 77) {  // 约30%概率 (77/255 ≈ 0.302)
            HSVColor_t color = effect_state.current_colors[0];
            /* 真正的随机亮度变化：在10%到100%目标亮度间随机 */
            uint8_t brightness_random = 26 + (uint8_t)(SimpleRandom() % 230); // 26 ~ 255
            color.value = (uint8_t)((uint16_t)color.value * brightness_random / 255);
            WS2812_SetHSV(i, color);
        } else {
            /* 熄灭 */
            HSVColor_t off = {0, 0, 0};
            WS2812_SetHSV(i, off);
        }
    }

    effect_state.current_step++;
}

/**
 * @brief 波浪特效
 * @details 颜色沿LED灯带呈正弦波形流动
 */
static void Effect_Wave(void)
{
    static const float WAVE_SPEED = 0.02f; // WAVE_SPEED（波浪速度）
    static const float WAVE_LENGTH = 20.0f; // WAVE_LENGTH（波长）

    HSVColor_t base_color = effect_state.current_colors[0];
    float time_factor = effect_state.current_step * WAVE_SPEED;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        HSVColor_t wave_color = base_color;

        // 正弦波值：-1.0 到 1.0
        float sine_value = sinf(2.0f * M_PI * ((float)i / WAVE_LENGTH + time_factor));

        // 将正弦波映射到亮度范围：0.3 ~ 1.0 倍基础亮度
        float brightness_factor = 0.1f + 0.9f * (sine_value + 1.0f) / 2.0f;

        // 只改变亮度，不改变色相和饱和度
        wave_color.value = (uint8_t)(base_color.value * brightness_factor);

        WS2812_SetHSV(i, wave_color);
    }

    effect_state.current_step++;
}

/**
 * @brief 逐个LED顺序渐变点亮特效
 * @details 每个LED从亮度0渐变到100%后，才开始下一个LED的渐变
 */
static void Effect_SequentialFadeIn(void)
{
    static const uint16_t STEPS_PER_LED = 50;  // 每个LED渐变的步数

    uint8_t current_led = (uint8_t)effect_state.position;

    /* 检查是否所有LED都已完成点亮 */
    if (current_led >= WS2812_NUM_LEDS) {
        effect_state.is_running = 0;  // 停止特效
        return;
    }

    /* 保持已点亮的LED为满亮度 */
    HSVColor_t full_brightness = effect_state.current_colors[0];
    for (uint8_t i = 0; i < current_led; i++) {
        WS2812_SetHSV(i, full_brightness);
    }

    /* 计算当前LED的亮度因子 (0.0 -> 1.0) */
    float brightness_factor = (float)effect_state.current_step / STEPS_PER_LED;
    if (brightness_factor > 1.0f) {
        brightness_factor = 1.0f;
    }

    /* 设置当前正在渐变的LED */
    HSVColor_t current_color = full_brightness;
    current_color.value = (uint8_t)(full_brightness.value * brightness_factor);
    WS2812_SetHSV(current_led, current_color);

    /* 熄灭尚未点亮的LED */
    HSVColor_t off = {0, 0, 0};
    for (uint8_t i = current_led + 1; i < WS2812_NUM_LEDS; i++) {
        WS2812_SetHSV(i, off);
    }

    /* 更新渐变步数 */
    effect_state.current_step++;

    /* 当前LED渐变完成，切换到下一个LED */
    if (effect_state.current_step > STEPS_PER_LED) {
        effect_state.current_step = 0;
        effect_state.position++;
    }
}

/**
 * @brief 流水渐变特效
 * @details 每个LED以固定时间偏移依次开始渐变，形成连续波浪流动
 */
static void Effect_WaveFadeIn(void)
{
    static const uint16_t FADE_STEPS   = 80;   // 单个LED完整渐变步数
    static const uint16_t STEP_OFFSET  = 12;   // 相邻LED启动偏移步数（越小越密集）

    uint16_t tick = effect_state.current_step;
    HSVColor_t target = effect_state.current_colors[0];

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        /* 计算当前LED已执行的步数（带偏移） */
        int16_t led_tick = (int16_t)tick - (int16_t)(i * STEP_OFFSET);

        if (led_tick < 0)
        {
            /* 还没轮到这个LED，保持熄灭 */
            HSVColor_t off = {0, 0, 0};
            WS2812_SetHSV(i, off);
        }
        else if (led_tick < FADE_STEPS)
        {
            /* 正在渐变中：亮度从 0 线性上升到目标值 */
            float factor = (float)led_tick / FADE_STEPS;
            HSVColor_t color = target;
            color.value = (uint8_t)(target.value * factor);
            WS2812_SetHSV(i, color);
        }
        else
        {
            /* 渐变完成，保持满亮度 */
            WS2812_SetHSV(i, target);
        }
    }

    effect_state.current_step++;

    /* 当最后一个LED也完成渐变后，停止特效 */
    uint16_t total_steps = (WS2812_NUM_LEDS - 1) * STEP_OFFSET + FADE_STEPS;
    if (tick >= total_steps)
    {
        /* 确保所有LED都处于目标颜色 */
        WS2812_SetAllHSV(target);
        effect_state.is_running = 0;
    }
}