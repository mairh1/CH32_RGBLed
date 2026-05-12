#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "ch32l103.h"
#include "debug.h"

#include "multi_button.h"
#include "fsm.h"
#include "bubble.h"

#include "tim.h"

#include "key_hal.h"
#include "key.h"

#include "ws2812_driver.h"
#include "ws2812.h"
#include "ws2812_effects.h"

#include "led_hal.h"
#include "led.h"

#include "adc.h"
#include "pwr.h"
#include "charg.h"

// ================= 全局状态机 =================
extern fsm_t my_fsm;
extern uint16_t System_BatVoltage;

// 状态枚举
typedef enum {
    STATE_IDLE,       // 0
    STATE_ACTIVE,     // 1
    STATE_CHARG,      // 2
    STATE_ERROR,      // 3
    STATE_COUNT       // 4
} my_states_t;

// 事件枚举
typedef enum {
    EVENT_START,        // 0
    EVENT_STOP,         // 1
    EVENT_FAULT,        // 2 故障
    EVENT_TIMEOUT,      // 3 超时事件
    EVENT_SINGLE_CLICK,  // 单击事件
    EVENT_DOUBLE_CLICK,  // 双击事件
    EVENT_LONG_CLICK    // 长按事件
} my_events_t;

// 声明为全局函数
void state_idle_handler(fsm_t * fsm, uint8_t event);
void state_active_handler(fsm_t * fsm, uint8_t event);
void state_charg_handler(fsm_t * fsm, uint8_t event);
void state_error_handler(fsm_t * fsm, uint8_t event);

void switch_WS2812_Style(uint8_t style);
#endif