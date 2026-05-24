/**
 * @file    main.c
 * @brief   主模块实现文件 — 系统入口与顶层业务逻辑
 * @details 实现系统初始化流程、主循环调度以及 FSM 各状态处理函数。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-19
 */

#include "main.h"
#include "ws2812_effects_config.h"

/** @brief 上电低压检测重复采样次数 */
#define LOW_BATTERY_SAMPLE_CNT  3

/** @brief ACTIVE 状态电池低压阈值（mV） */
#define ACTIVE_BAT_LOW_THRESHOLD_MV    3300

/** @brief ACTIVE 状态电池检测间隔（10ms tick 数，100 = 1秒） */
#define ACTIVE_BAT_CHECK_TICKS         100

/** @brief 系统主状态机实例 */
fsm_t my_fsm;

/** @brief 系统电池电压（mV） */
uint16_t system_bat_voltage;

/** @brief FSM 状态处理函数表 */
static const fsm_state_handler_t my_state_table[STATE_COUNT] = {
    [STATE_IDLE]   = main_state_idle,
    [STATE_ACTIVE] = main_state_active,
    [STATE_CHARG]  = main_state_charg,
    [STATE_ERROR]  = main_state_error
};

/**
 * @brief  检测低压状态，电压不足则进入休眠等待
 * @details 读取一次 ADC 电压值，与关机阈值比较。若电压过低则设置休眠
 *          定时器计数值和开关标志，系统将在主循环中进入 STOP 模式。
 * @note   被 state_idle_handler 在双击和长按事件中调用
 * @return 1-电压过低已进入休眠等待, 0-电压正常
 */
static uint8_t main_check_low_battery_sleep(void);

static void main_active_battery_check(void);

/**
 * @brief  系统主函数
 * @return int 本函数不应返回
 */
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();

    Delay_Init();
    // USART_Printf_Init(115200);
    // printf("SystemClk:%d\r\n", SystemCoreClock);
    // printf("开机自检中。。。\n");

    fsm_status_t status = fsm_init(&my_fsm, STATE_IDLE, my_state_table, NULL);

    if (status != FSM_OK)
    {
        // printf("FSM init failed: %d\n", status);
        while (1);
    }

    tim2_int_init(100, 9600);

    key_init();

    charg_gpio_init();

    adc_init_peripheral();

    multi_led_init();

    ws2812_effects_init();

    for (uint8_t i = 0; i < LOW_BATTERY_SAMPLE_CNT; i++)
    {
        system_bat_voltage = adc_get_voltage();
    }

    // printf("电池电压 --> %dmV\n", system_bat_voltage);

    if (system_bat_voltage < ADC_SHUTDOWN_VOLTAGE)
    {
        for (uint32_t i = 0; i < 5; i++)
        {
            multi_led_on(LED_ID_1);
            Delay_Ms(200);
            multi_led_off(LED_ID_1);
            Delay_Ms(200);
        }
        // printf("电池电压低,自动进入休眠模式。\n");
        sleep_timer_cnt = SLEEP_TIMER;
        sleep_timer_switch_flag = ENABLE;
    }
    else
    {
        // printf("自检结束！\n");
    }

    while (1)
    {
        system_sleep_wake_callback();

        system_enter_stop_mode();

        multi_led_process();

        charg_check_state();

        ws2812_effects_update();

        main_active_battery_check();
    }
}

/**
 * @brief  检测低压状态，电压不足则进入休眠等待
 * @details 读取一次 ADC 电压值，与关机阈值比较。若电压过低则设置休眠
 *          定时器计数值和开关标志，系统将在主循环中进入 STOP 模式。
 * @note   被 state_idle_handler 在双击和长按事件中调用
 * @return 1-电压过低已进入休眠等待, 0-电压正常
 */
static uint8_t main_check_low_battery_sleep(void)
{
    system_bat_voltage = adc_get_voltage();
    // printf("bat_voltage -> %d\n", system_bat_voltage);

    if (system_bat_voltage < ADC_SHUTDOWN_VOLTAGE)
    {
        // printf("电池电压低,自动进入休眠模式。\n");
        sleep_timer_cnt = SLEEP_TIMER;
        sleep_timer_switch_flag = ENABLE;
        return 1;
    }
    return 0;
}

/**
 * @brief  ACTIVE 状态电池电压周期性检测
 * @details 以 1 秒为间隔采样电池电压。仅在 STATE_ACTIVE 状态下生效。
 *          当电压低于 ACTIVE_BAT_LOW_THRESHOLD_MV 时，关闭 WS2812、
 *          切换回 STATE_IDLE 并触发自动休眠。
 * @note   使用 led_system_tick（10ms 递增）作为时间基准，
 *          100 个 tick 对应 1 秒间隔。
 */
static void main_active_battery_check(void)
{
    static uint32_t last_tick = 0;
    uint32_t current_tick = led_system_tick;

    if (fsm_get_state(&my_fsm) != STATE_ACTIVE)
    {
        last_tick = current_tick;
        return;
    }

    if ((current_tick - last_tick) < ACTIVE_BAT_CHECK_TICKS)
        return;

    last_tick = current_tick;

    system_bat_voltage = adc_get_voltage();

    if (system_bat_voltage < ACTIVE_BAT_LOW_THRESHOLD_MV)
    {
        ws2812_power_off_sequence();

        fsm_set_state(&my_fsm, STATE_IDLE);

        sleep_timer_cnt = SLEEP_TIMER;
        sleep_timer_switch_flag = ENABLE;
    }
}

/**
 * @brief  空闲状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 * @note   该状态下：单击显示电量，双击检测低电量后休眠，长按启动 WS2812
 */
void main_state_idle(fsm_t *fsm, uint8_t event)
{
    sleep_timer_cnt = 0;

    switch (event)
    {
        case EVENT_SINGLE_CLICK:
        {
            // printf("[IDLE] Button : Single Click\n");

            uint16_t voltage = adc_get_voltage();
            // printf("bat_voltage -> %d\n", voltage);

            led_display_current_power(voltage, 500);
            break;
        }

        case EVENT_DOUBLE_CLICK:
        {
            // printf("[IDLE] Button : Double Click\n");

            if (main_check_low_battery_sleep())
            {
                break;
            }
            break;
        }

        case EVENT_LONG_CLICK:
        {
            // printf("[IDLE] Button : Long Click\n");

            if (main_check_low_battery_sleep()) 
            {
                break;
            }

            ws2812_power_on_sequence();

            fsm_set_state(fsm, STATE_ACTIVE);

            ws2812_switch_style(ws2812_style);
            break;
        }

        default:
            // printf("[IDLE] Ignore the event: %d\n", event);
            break;
    }
}

/**
 * @brief  工作状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 * @note   该状态下：双击切换特效，长按关闭 WS2812 返回空闲状态
 */
void main_state_active(fsm_t *fsm, uint8_t event)
{
    sleep_timer_cnt = 0;

    switch (event)
    {
        case EVENT_SINGLE_CLICK:
        {
            // printf("[ACTIVE] Button : Single Click\n");
            
            effect_state_t *state = ws2812_effects_get_state();

            uint16_t temp = state->current_colors[0].value + 26;

            uint8_t new_val = (temp > 255) ? 26 : (uint8_t)temp;

            ws2812_brightness = new_val;

            for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) 
            {
                state->current_colors[i].value = new_val;
            }

            if (!state->is_running && state->current_effect != EFFECT_NONE) 
            {
                ws2812_set_all_hsv(state->current_colors[0]);
                ws2812_update();
            }
            break;
        }

        case EVENT_DOUBLE_CLICK:
        {
            // printf("[ACTIVE] Button : Double Click\n");

            if (ws2812_style >= WS2812_STYLE_MAX - 1)
                ws2812_style = 0;
            else
                ws2812_style++;

            ws2812_switch_style(ws2812_style);
            break;
        }

        case EVENT_LONG_CLICK:
            ws2812_power_off_sequence();

            fsm_set_state(fsm, STATE_IDLE);
            break;

        default:
            // printf("[ACTIVE] Ignore the event: %d\n", event);
            break;
    }
}

/**
 * @brief  充电状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 * @note   该状态下：EVENT_START 禁用休眠和 WS2812、开启 ADC 周期采样；
 *                  EVENT_STOP 恢复休眠、关闭 LED
 */
void main_state_charg(fsm_t *fsm, uint8_t event)
{
    switch (event)
    {
        case EVENT_START:
            sleep_timer_switch_flag = DISABLE;
            sleep_timer_cnt = 0;

            ws2812_power_off();

            charg.tick_flag = SET;

            // printf("charg EVENT START!\n");
            break;

        case EVENT_STOP:
            sleep_timer_switch_flag = ENABLE;
            sleep_timer_cnt = 0;

            charg.tick_flag = RESET;

            charg.tick_cnt = 0;

            multi_led_off(LED_ID_1);
            multi_led_off(LED_ID_2);
            multi_led_off(LED_ID_3);
            multi_led_off(LED_ID_4);

            // printf("charg EVENT STOP!\n");
            break;

        default:
            // printf("[CHARG] Ignored event: %d \n", event);
            break;
    }
}

/**
 * @brief  错误状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 */
void main_state_error(fsm_t *fsm, uint8_t event)
{
    switch (event)
    {
        default:
            // printf("[ERROR] Ignored event: %d (please send the STOP command first)\n", event);
            break;
    }
}
