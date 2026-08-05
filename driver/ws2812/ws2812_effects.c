/**
 * @file    ws2812_effects.c
 * @brief   WS2812 LED 特效控制源文件
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#include "ws2812_effects.h"
#include "ws2812_effects_config.h"
#include "ws2812.h"
#include <string.h>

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

static const uint16_t effect_update_interval[EFFECT_MAX] = {
    10, 10, 10, 10, 100, 12, 35, 1, 1
};

static const hsv_color_t off_color = {0, 0, 0};

static effect_state_t effect_state;
static volatile uint32_t ws2812_effects_tick = 0;
static uint8_t effects_initialized = 0;
static ws2812_status_t s_effects_status = WS2812_STATUS_OK;
static uint32_t ws2812_effects_random_seed = 0xACE1;

static void ws2812_effect_reset_state(void);
static void ws2812_effect_process_fade_out(void);
static uint8_t ws2812_effect_is_any_led_on(void);
static ws2812_status_t ws2812_effects_refresh(void);

static void ws2812_effect_static_color(void);
static void ws2812_effect_breathing(void);
static void ws2812_effect_rainbow(void);
static void ws2812_effect_random_blink(void);
static void ws2812_effect_heartbeat(void);
static void ws2812_effect_wave(void);
static void ws2812_effect_sequential_fade_in(void);
static void ws2812_effect_wave_fade_in(void);

typedef void (*ws2812_effect_handler_t)(void);

static const ws2812_effect_handler_t effect_handler_table[EFFECT_MAX] = {
    NULL,
    ws2812_effect_static_color,
    ws2812_effect_breathing,
    ws2812_effect_rainbow,
    ws2812_effect_random_blink,
    ws2812_effect_heartbeat,
    ws2812_effect_wave,
    ws2812_effect_sequential_fade_in,
    ws2812_effect_wave_fade_in
};

/**
 * @brief  简单的32位伪随机数生成器 (LFSR)
 */
static uint32_t ws2812_effect_random(void)
{
    ws2812_effects_random_seed = (ws2812_effects_random_seed >> 1) ^
                                  (-(ws2812_effects_random_seed & 1u) & 0xD0000001u);
    return ws2812_effects_random_seed;
}

/**
 * @brief  特效系统初始化
 */
ws2812_status_t ws2812_effects_init(void)
{
    ws2812_effect_reset_state();
    ws2812_effects_tick = 0;
    effects_initialized = 0;
    s_effects_status = ws2812_init();

    if (s_effects_status != WS2812_STATUS_OK)
    {
        return s_effects_status;
    }

    effects_initialized = 1;
    return WS2812_STATUS_OK;
}

/**
 * @brief  重置特效状态
 */
static void ws2812_effect_reset_state(void)
{
    memset(&effect_state, 0, sizeof(effect_state));
}

/**
 * @brief  刷新一帧并在 DMA 故障时进入安全停用状态
 */
static ws2812_status_t ws2812_effects_refresh(void)
{
    if (s_effects_status != WS2812_STATUS_OK)
    {
        return s_effects_status;
    }

    s_effects_status = ws2812_update();
    if (s_effects_status != WS2812_STATUS_OK)
    {
        effect_state.is_running = 0;
        effect_state.fade_out_active = 0;
        effect_state.pending_effect_active = 0;
        effects_initialized = 0;
    }

    return s_effects_status;
}

/**
 * @brief  10ms 定时中断处理函数
 */
void ws2812_effects_timer_isr(void)
{
    ws2812_effects_tick += 10;
}

/**
 * @brief  非阻塞式特效更新
 */
ws2812_status_t ws2812_effects_update(void)
{
    if (s_effects_status != WS2812_STATUS_OK)
    {
        return s_effects_status;
    }

    if (effect_state.fade_out_active)
    {
        if ((ws2812_effects_tick - effect_state.last_update_tick) >= 20)
        {
            effect_state.last_update_tick = ws2812_effects_tick;
            ws2812_effect_process_fade_out();
            return ws2812_effects_refresh();
        }
        return WS2812_STATUS_OK;
    }

    if (!effects_initialized || !effect_state.is_running)
        return WS2812_STATUS_OK;

    effect_type_t type = effect_state.current_effect;
    uint16_t interval = (type < EFFECT_MAX) ? effect_update_interval[type] : 10;

    if ((ws2812_effects_tick - effect_state.last_update_tick) >= interval)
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

        return ws2812_effects_refresh();
    }

    return WS2812_STATUS_OK;
}

/**
 * @brief  开始/更新特效
 */
void ws2812_effects_start(effect_params_t params)
{
    uint8_t need_fadeout = 0;

    if (effect_state.is_running || effect_state.fade_out_active)
    {
        need_fadeout = 1;
    }
    else if (ws2812_effect_is_any_led_on())
    {
        need_fadeout = 1;
    }

    if (need_fadeout)
    {
        for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
            ws2812_get_hsv(i, &effect_state.fade_start_colors[i]);

        effect_state.fade_out_active = 1;
        effect_state.fade_out_step = 0;
        effect_state.pending_effect = params;
        effect_state.pending_effect_active = 1;
        effect_state.is_running = 0;
        return;
    }

    effect_state.current_effect = params.type;
    effect_state.last_update_tick = ws2812_effects_tick;
    effect_state.current_step = 0;
    effect_state.direction = 0;
    effect_state.position = 0;
    effect_state.is_running = 1;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        effect_state.current_colors[i] = params.color;
        effect_state.current_colors[i].value = ws2812_brightness;
    }

    (void)ws2812_effects_update();
}

/**
 * @brief  立即停止当前特效
 */
void ws2812_effects_stop(void)
{
    effect_state.is_running = 0;
    ws2812_effect_reset_state();
    ws2812_clear_all();
    (void)ws2812_effects_refresh();
}

/**
 * @brief  获取当前特效状态
 */
effect_state_t* ws2812_effects_get_state(void)
{
    return &effect_state;
}

/**
 * @brief  检测是否有 LED 处于点亮状态
 */
static uint8_t ws2812_effect_is_any_led_on(void)
{
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        hsv_color_t hsv;
        ws2812_get_hsv(i, &hsv);
        if (hsv.value > 0)
            return 1;
    }
    return 0;
}

/**
 * @brief  暂停/恢复特效
 */
void ws2812_effects_pause(uint8_t pause)
{
    if (pause) {
        effect_state.is_running = 0;
    } else {
        effect_state.is_running = 1;
        effect_state.last_update_tick = ws2812_effects_tick;
    }
}

/**
 * @brief  调整特效亮度（增量调整，自动回绕）
 * @param  delta  亮度增量（正负均可）
 * @details 在当前亮度基础上叠加 delta，超过 255 则回绕到 delta 起始值。
 *          非运行态下若当前特效非空则立即刷新显示。
 */
void ws2812_effects_adjust_brightness(int16_t delta)
{
    int16_t temp = (int16_t)effect_state.current_colors[0].value + delta;

    uint8_t new_val = (temp > 255) ? (uint8_t)delta : (uint8_t)temp;
    if (new_val > 255)
    {
        new_val = 255;
    }

    ws2812_brightness = new_val;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        effect_state.current_colors[i].value = new_val;
    }

    if ((!effect_state.is_running) && (effect_state.current_effect != EFFECT_NONE))
    {
        ws2812_set_all_hsv(effect_state.current_colors[0]);
        (void)ws2812_effects_refresh();
    }
}

/**
 * @brief  渐变退出处理（定点运算）
 */
static void ws2812_effect_process_fade_out(void)
{
    uint16_t remaining = WS2812_EFFECT_FADE_STEPS - effect_state.fade_out_step;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        if (effect_state.fade_start_colors[i].value == 0)
        {
            ws2812_set_hsv(i, off_color);
            continue;
        }

        hsv_color_t c = effect_state.fade_start_colors[i];
        c.value = (uint8_t)((uint32_t)c.value * remaining / WS2812_EFFECT_FADE_STEPS);
        ws2812_set_hsv(i, c);
    }

    effect_state.fade_out_step++;

    if (effect_state.fade_out_step > WS2812_EFFECT_FADE_STEPS)
    {
        effect_state.fade_out_active = 0;
        ws2812_clear_all();

        if (effect_state.pending_effect_active)
        {
            effect_state.pending_effect_active = 0;

            effect_state.current_effect = effect_state.pending_effect.type;
            effect_state.last_update_tick = ws2812_effects_tick;
            effect_state.current_step = 0;
            effect_state.direction = 0;
            effect_state.position = 0;
            effect_state.is_running = 1;

            for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
            {
                effect_state.current_colors[i] = effect_state.pending_effect.color;
                effect_state.current_colors[i].value = ws2812_brightness;
            }
        }
    }
}

/**
 * @brief  静态颜色特效
 */
static void ws2812_effect_static_color(void)
{
    ws2812_set_all_hsv(effect_state.current_colors[0]);
    effect_state.is_running = 0;
}

/**
 * @brief  呼吸灯特效（查表 + 非线性曲线）
 */
static void ws2812_effect_breathing(void)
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

    hsv_color_t color = effect_state.current_colors[0];
    color.value = (uint8_t)((uint16_t)color.value * curve_val / 255);

    ws2812_set_all_hsv(color);
}

/**
 * @brief  彩虹渐变特效
 */
static void ws2812_effect_rainbow(void)
{
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        hsv_color_t color;
        color.hue = (effect_state.current_colors[0].hue + i * 30 + effect_state.current_step) % 360;
        color.saturation = effect_state.current_colors[0].saturation;
        color.value = effect_state.current_colors[0].value;
        ws2812_set_hsv(i, color);
    }
    effect_state.current_step++;
}

/**
 * @brief  心跳特效（双脉冲查表 + 非线性曲线）
 * @details 模拟"咚-哒-停"心跳节律，1.2 秒/周期（12ms × 100 步）
 */
static void ws2812_effect_heartbeat(void)
{
    static const uint8_t heartbeat_curve[100] = {
          0,  0,  0, 20, 60,120,200,255,
        255,255,255,255,255,180, 80, 30,
         10, 40,100,170,220,255,255,255,
        255,204,204,204,204,204,150, 80,
         30, 10,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0,  0,  0,  0,  0,
          0,  0,  0,  0
    };

    static const uint16_t HEARTBEAT_STEPS = 100;

    effect_state.current_step = (effect_state.current_step + 1) % HEARTBEAT_STEPS;

    uint8_t curve_val = heartbeat_curve[effect_state.current_step];

    hsv_color_t color = effect_state.current_colors[0];
    color.value = (uint8_t)((uint16_t)color.value * curve_val / 255);

    ws2812_set_all_hsv(color);
}

/**
 * @brief  随机闪烁特效
 */
static void ws2812_effect_random_blink(void)
{
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        uint32_t rand_val = ws2812_effect_random();
        uint8_t random_byte = (uint8_t)(rand_val & 0xFF);

        if (random_byte < 77) {
            hsv_color_t color = effect_state.current_colors[0];
            uint8_t brightness_random = 26 + (uint8_t)((rand_val >> 8) % 230);
            color.value = (uint8_t)((uint16_t)color.value * brightness_random / 255);
            ws2812_set_hsv(i, color);
        } else {
            ws2812_set_hsv(i, off_color);
        }
    }

    effect_state.current_step++;
}

/**
 * @brief  波浪特效（查表替代 sinf）
 */
static void ws2812_effect_wave(void)
{
    hsv_color_t base_color = effect_state.current_colors[0];
    uint16_t phase = effect_state.current_step * 2;

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        hsv_color_t wave_color = base_color;

        uint8_t table_index = (uint8_t)(((WS2812_NUM_LEDS - 1 - i) * 8 + phase) & 0x3F);
        uint8_t sine_val = sine_table[table_index];

        uint16_t brightness = (uint16_t)26 + (uint16_t)sine_val * 229 / 255;

        wave_color.value = (uint8_t)((uint16_t)base_color.value * brightness / 255);

        ws2812_set_hsv(i, wave_color);
    }

    effect_state.current_step++;
}

/**
 * @brief  逐个 LED 顺序渐变点亮特效（定点运算）
 */
static void ws2812_effect_sequential_fade_in(void)
{
    static const uint16_t STEPS_PER_LED = 50;

    uint8_t current_led = (uint8_t)effect_state.position;

    if (current_led >= WS2812_NUM_LEDS) {
        effect_state.is_running = 0;
        return;
    }

    hsv_color_t full_brightness = effect_state.current_colors[0];
    for (uint8_t i = 0; i < current_led; i++) {
        ws2812_set_hsv(i, full_brightness);
    }

    uint16_t step_val = effect_state.current_step;
    if (step_val > STEPS_PER_LED) step_val = STEPS_PER_LED;

    hsv_color_t cur = full_brightness;
    cur.value = (uint8_t)((uint32_t)full_brightness.value * step_val / STEPS_PER_LED);
    ws2812_set_hsv(current_led, cur);

    for (uint8_t i = current_led + 1; i < WS2812_NUM_LEDS; i++) {
        ws2812_set_hsv(i, off_color);
    }

    effect_state.current_step++;

    if (effect_state.current_step > STEPS_PER_LED) {
        effect_state.current_step = 0;
        effect_state.position++;
    }
}

/**
 * @brief  流水渐变特效（定点运算）
 */
static void ws2812_effect_wave_fade_in(void)
{
    static const uint16_t FADE_STEPS  = 80;
    static const uint16_t STEP_OFFSET = 12;

    uint16_t tick = effect_state.current_step;
    hsv_color_t target = effect_state.current_colors[0];

    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++)
    {
        int16_t led_tick = (int16_t)tick - (int16_t)(i * STEP_OFFSET);

        if (led_tick < 0)
        {
            ws2812_set_hsv(i, off_color);
        }
        else if ((uint16_t)led_tick < FADE_STEPS)
        {
            hsv_color_t color = target;
            color.value = (uint8_t)((uint32_t)target.value * (uint16_t)led_tick / FADE_STEPS);
            ws2812_set_hsv(i, color);
        }
        else
        {
            ws2812_set_hsv(i, target);
        }
    }

    effect_state.current_step++;

    uint16_t total_steps = (WS2812_NUM_LEDS - 1) * STEP_OFFSET + FADE_STEPS;
    if (tick >= total_steps)
    {
        ws2812_set_all_hsv(target);
        effect_state.is_running = 0;
    }
}
