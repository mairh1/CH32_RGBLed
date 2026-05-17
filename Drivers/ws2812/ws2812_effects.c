/**
 * @file ws2812_effects.c
 * @brief WS2812 LED特效控制源文件
 * @version 3.0
 * @date 2026-03-28
 */

#include "ws2812_effects.h"
#include "ws2812.h"
#include <string.h>

/* 正弦查表 (64点, 0~255映射) ------------------------------------------*/
static const uint8_t sine_table[64] = {
    128,140,152,164,176,188,198,208,
    218,226,234,240,245,250,253,255,
    255,253,250,245,240,234,226,218,
    208,198,188,176,164,152,140,128,
    116,104, 92, 80, 68, 58, 48, 38,
     28, 22, 16, 10,  5,  3,  0,  0,
      0,  3,  5, 10, 16, 22, 28, 38,
     48, 58, 68, 80, 92,104,116,128
};

/* 呼吸灯非线性查表 (100步, ease-in-out曲线, 0~255) ---------------------*/
static const uint8_t breathing_curve[100] = {
      0,  0,  0,  1,  1,  2,  3,  4,  5,  7,
      9, 11, 14, 17, 20, 24, 28, 33, 38, 44,
     50, 56, 63, 70, 77, 84, 91, 98,105,112,
    119,125,131,137,142,147,151,155,158,161,
    163,165,166,167,167,167,166,165,163,161,
    158,155,151,147,142,137,131,125,119,112,
    105, 98, 91, 84, 77, 70, 63, 56, 50, 44,
     38, 33, 28, 24, 20, 17, 14, 11,  9,  7,
      5,  4,  3,  2,  1,  1,  0,  0,  0,  0,
      0,  0,  0,  0,  0,  0,  0,  0,  0,  0
};

/* 特效更新间隔查表 (按EffectType_t枚举索引) ----------------------------*/
static const uint16_t effect_update_interval[EFFECT_MAX] = {
    10, 10, 10, 10, 50, 100, 35, 1, 1
};

/* 关闭颜色常量 ----------------------------------------------------------*/
static const HSVColor_t off_color = {0, 0, 0};

/* 私有变量 --------------------------------------------------------------*/
static EffectState_t effect_state;
static volatile uint32_t ws2812_effects_tick = 0;
static uint8_t effects_initialized = 0;
static uint32_t ws2812_effects_random_seed = 0xACE1;

/* 私有函数声明 ----------------------------------------------------------*/
static void WS2812_Effect_ResetState(void);
static void WS2812_Effect_ProcessFadeOut(void);
static uint8_t WS2812_Effect_IsAnyLEDOn(void);

static void WS2812_Effect_StaticColor(void);
static void WS2812_Effect_Breathing(void);
static void WS2812_Effect_Rainbow(void);
static void WS2812_Effect_Chase(void);
static void WS2812_Effect_RandomBlink(void);
static void WS2812_Effect_Wave(void);
static void WS2812_Effect_SequentialFadeIn(void);
static void WS2812_Effect_WaveFadeIn(void);

/* 特效处理函数指针类型 --------------------------------------------------*/
typedef void (*WS2812_Effect_Handler_t)(void);

/* 特效处理函数查表 (按EffectType_t枚举索引) ----------------------------*/
static const WS2812_Effect_Handler_t effect_handler_table[EFFECT_MAX] = {
    NULL,                           /* EFFECT_NONE */
    WS2812_Effect_StaticColor,      /* EFFECT_STATIC */
    WS2812_Effect_Breathing,        /* EFFECT_BREATHING */
    WS2812_Effect_Rainbow,          /* EFFECT_RAINBOW */
    WS2812_Effect_Chase,            /* EFFECT_CHASE */
    WS2812_Effect_RandomBlink,      /* EFFECT_RANDOM_BLINK */
    WS2812_Effect_Wave,             /* EFFECT_WAVE */
    WS2812_Effect_SequentialFadeIn, /* EFFECT_SEQUENTIAL_FADEIN */
    WS2812_Effect_WaveFadeIn        /* EFFECT_WAVE_FADEIN */
};

/**
 * @brief 简单的32位伪随机数生成器 (LFSR)
 */
static uint32_t WS2812_Effect_Random(void)
{
    ws2812_effects_random_seed = (ws2812_effects_random_seed >> 1) ^
                                  (-(ws2812_effects_random_seed & 1u) & 0xD0000001u);
    return ws2812_effects_random_seed;
}

/**
 * @brief 特效系统初始化
 */
void WS2812_Effects_Init(void)
{
    if (effects_initialized) return;

    WS2812_Effect_ResetState();
    ws2812_effects_tick = 0;

    WS2812_Init();

    effects_initialized = 1;
}

/**
 * @brief 重置特效状态
 */
static void WS2812_Effect_ResetState(void)
{
    memset(&effect_state, 0, sizeof(effect_state));
}

/**
 * @brief 10ms定时中断处理函数
 */
void WS2812_Effects_TimerISR(void)
{
    ws2812_effects_tick += 10;
}

/**
 * @brief 非阻塞式特效更新
 */
void WS2812_Effects_Update(void)
{
    if (effect_state.fade_out_active)
    {
        if ((ws2812_effects_tick - effect_state.last_update_tick) >= 20)
        {
            effect_state.last_update_tick = ws2812_effects_tick;
            WS2812_Effect_ProcessFadeOut();
            WS2812_Update();
        }
        return;
    }

    if (!effects_initialized || !effect_state.is_running)
        return;

    EffectType_t type = effect_state.current_effect;
    uint16_t update_interval = (type < EFFECT_MAX) ? effect_update_interval[type] : 10;

    if ((ws2812_effects_tick - effect_state.last_update_tick) >= update_interval)
    {
        effect_state.last_update_tick = ws2812_effects_tick;

        if (type < EFFECT_MAX && effect_handler_table[type] != NULL)
        {
            effect_handler_table[type]();
        }
        else
        {
            effect_state.is_running = 0;
        }

        WS2812_Update();
    }
}

/**
 * @brief 开始/更新特效
 */
void WS2812_Effects_Start(EffectParams_t params)
{
    uint8_t need_fadeout = 0;

    if (effect_state.is_running || effect_state.fade_out_active)
    {
        need_fadeout = 1;
    }
    else if (WS2812_Effect_IsAnyLEDOn())
    {
        need_fadeout = 1;
    }

    if (need_fadeout)
    {
        for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
            WS2812_GetHSV(i, &effect_state.fade_start_colors[i]);

        effect_state.fade_out_active       = 1;
        effect_state.fade_out_step         = 0;
        effect_state.pending_effect        = params;
        effect_state.pending_effect_active = 1;
        effect_state.is_running            = 0;
        return;
    }

    effect_state.current_effect   = params.type;
    effect_state.last_update_tick = ws2812_effects_tick;
    effect_state.current_step     = 0;
    effect_state.direction        = 0;
    effect_state.position         = 0;
    effect_state.is_running       = 1;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
        effect_state.current_colors[i] = params.color;

    WS2812_Effects_Update();
}

/**
 * @brief 立即停止当前特效
 */
void WS2812_Effects_Stop(void)
{
    effect_state.is_running = 0;
    WS2812_Effect_ResetState();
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
 */
static uint8_t WS2812_Effect_IsAnyLEDOn(void)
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
        effect_state.last_update_tick = ws2812_effects_tick;
    }
}

/**
 * @brief 渐变退出处理（定点运算）
 */
static void WS2812_Effect_ProcessFadeOut(void)
{
    uint16_t remaining = WS2812_EFFECT_FADE_STEPS - effect_state.fade_out_step;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        if (effect_state.fade_start_colors[i].value == 0)
        {
            WS2812_SetHSV(i, off_color);
            continue;
        }

        HSVColor_t c = effect_state.fade_start_colors[i];
        c.value = (uint8_t)((uint32_t)c.value * remaining / WS2812_EFFECT_FADE_STEPS);
        WS2812_SetHSV(i, c);
    }

    effect_state.fade_out_step++;

    if (effect_state.fade_out_step > WS2812_EFFECT_FADE_STEPS)
    {
        effect_state.fade_out_active = 0;
        WS2812_ClearAll();

        if (effect_state.pending_effect_active)
        {
            effect_state.pending_effect_active = 0;

            effect_state.current_effect   = effect_state.pending_effect.type;
            effect_state.last_update_tick = ws2812_effects_tick;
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
static void WS2812_Effect_StaticColor(void)
{
    WS2812_SetAllHSV(effect_state.current_colors[0]);
    effect_state.is_running = 0;
}

/**
 * @brief 呼吸灯特效（查表 + 非线性曲线）
 */
static void WS2812_Effect_Breathing(void)
{
    static const uint16_t BREATHING_STEPS = 100;
    static const uint16_t TOTAL_STEPS = 2 * BREATHING_STEPS;

    effect_state.current_step = (effect_state.current_step + 1) % TOTAL_STEPS;

    uint16_t table_index;
    if (effect_state.current_step < BREATHING_STEPS)
        table_index = effect_state.current_step;
    else
        table_index = TOTAL_STEPS - 1 - effect_state.current_step;

    uint8_t curve_val = breathing_curve[table_index];

    HSVColor_t color = effect_state.current_colors[0];
    color.value = (uint8_t)((uint16_t)color.value * curve_val / 255);

    WS2812_SetAllHSV(color);
}

/**
 * @brief 彩虹渐变特效
 */
static void WS2812_Effect_Rainbow(void)
{
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        HSVColor_t color;
        color.hue = (effect_state.current_colors[0].hue + i * 30 + effect_state.current_step) % 360;
        color.saturation = effect_state.current_colors[0].saturation;
        color.value = effect_state.current_colors[0].value;
        WS2812_SetHSV(i, color);
    }
    effect_state.current_step++;
}

/**
 * @brief 追逐特效（优化：只更新变化的LED）
 */
static void WS2812_Effect_Chase(void)
{
    uint16_t prev_pos;

    if (effect_state.direction == 0)
    {
        prev_pos = effect_state.position > 0 ? effect_state.position - 1 : WS2812_NUM_LEDS - 1;
    }
    else
    {
        prev_pos = effect_state.position < WS2812_NUM_LEDS - 1 ?
                   effect_state.position + 1 : 0;
    }

    WS2812_SetHSV(prev_pos, off_color);
    WS2812_SetHSV(effect_state.position, effect_state.current_colors[0]);

    if (effect_state.direction == 0) {
        effect_state.position++;
        if (effect_state.position >= WS2812_NUM_LEDS - 1) {
            effect_state.direction = 1;
        }
    } else {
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
static void WS2812_Effect_RandomBlink(void)
{
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        uint32_t rand_val = WS2812_Effect_Random();
        uint8_t random_byte = (uint8_t)(rand_val & 0xFF);

        if (random_byte < 77) {
            HSVColor_t color = effect_state.current_colors[0];
            uint8_t brightness_random = 26 + (uint8_t)((rand_val >> 8) % 230);
            color.value = (uint8_t)((uint16_t)color.value * brightness_random / 255);
            WS2812_SetHSV(i, color);
        } else {
            WS2812_SetHSV(i, off_color);
        }
    }

    effect_state.current_step++;
}

/**
 * @brief 波浪特效（查表替代sinf）
 */
static void WS2812_Effect_Wave(void)
{
    HSVColor_t base_color = effect_state.current_colors[0];
    uint16_t phase = effect_state.current_step * 2;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        HSVColor_t wave_color = base_color;

        uint8_t table_index = (uint8_t)((i * 8 + phase) & 0x3F);
        uint8_t sine_val = sine_table[table_index];

        uint16_t brightness = (uint16_t)26 + (uint16_t)sine_val * 229 / 255;

        wave_color.value = (uint8_t)((uint16_t)base_color.value * brightness / 255);

        WS2812_SetHSV(i, wave_color);
    }

    effect_state.current_step++;
}

/**
 * @brief 逐个LED顺序渐变点亮特效（定点运算）
 */
static void WS2812_Effect_SequentialFadeIn(void)
{
    static const uint16_t STEPS_PER_LED = 50;

    uint8_t current_led = (uint8_t)effect_state.position;

    if (current_led >= WS2812_NUM_LEDS) {
        effect_state.is_running = 0;
        return;
    }

    HSVColor_t full_brightness = effect_state.current_colors[0];
    for (uint8_t i = 0; i < current_led; i++) {
        WS2812_SetHSV(i, full_brightness);
    }

    uint16_t step_val = effect_state.current_step;
    if (step_val > STEPS_PER_LED) step_val = STEPS_PER_LED;

    HSVColor_t current_color = full_brightness;
    current_color.value = (uint8_t)((uint32_t)full_brightness.value * step_val / STEPS_PER_LED);
    WS2812_SetHSV(current_led, current_color);

    for (uint8_t i = current_led + 1; i < WS2812_NUM_LEDS; i++) {
        WS2812_SetHSV(i, off_color);
    }

    effect_state.current_step++;

    if (effect_state.current_step > STEPS_PER_LED) {
        effect_state.current_step = 0;
        effect_state.position++;
    }
}

/**
 * @brief 流水渐变特效（定点运算）
 */
static void WS2812_Effect_WaveFadeIn(void)
{
    static const uint16_t FADE_STEPS   = 80;
    static const uint16_t STEP_OFFSET  = 12;

    uint16_t tick = effect_state.current_step;
    HSVColor_t target = effect_state.current_colors[0];

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        int16_t led_tick = (int16_t)tick - (int16_t)(i * STEP_OFFSET);

        if (led_tick < 0)
        {
            WS2812_SetHSV(i, off_color);
        }
        else if ((uint16_t)led_tick < FADE_STEPS)
        {
            HSVColor_t color = target;
            color.value = (uint8_t)((uint32_t)target.value * (uint16_t)led_tick / FADE_STEPS);
            WS2812_SetHSV(i, color);
        }
        else
        {
            WS2812_SetHSV(i, target);
        }
    }

    effect_state.current_step++;

    uint16_t total_steps = (WS2812_NUM_LEDS - 1) * STEP_OFFSET + FADE_STEPS;
    if (tick >= total_steps)
    {
        WS2812_SetAllHSV(target);
        effect_state.is_running = 0;
    }
}
