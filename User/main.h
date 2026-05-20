/**
 * @file    main.h
 * @brief   主模块头文件
 * @details 集中包含所有外设/中间件头文件，定义全局状态机实例与状态/事件枚举，
 *          声明状态处理函数。
 *          本文件是项目的顶层头文件，各业务模块通过包含 main.h 访问全局资源。
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-19
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#ifndef MAIN_H
#define MAIN_H

/*============================================================================*/
/*                          标准库头文件                                        */
/*============================================================================*/
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

/*============================================================================*/
/*                          MCU 与调试头文件                                    */
/*============================================================================*/
#include "ch32l103.h"
#include "debug.h"

/*============================================================================*/
/*                          中间件头文件                                        */
/*============================================================================*/
#include "multi_button.h"   /**< 按键事件检测中间件 */
#include "fsm.h"            /**< 有限状态机中间件 */
#include "bubble.h"         /**< 冒泡排序工具 */

/*============================================================================*/
/*                          外设驱动头文件                                      */
/*============================================================================*/
#include "adc.h"            /**< ADC 采样与电压转换 */
#include "tim.h"            /**< 定时器配置 */
#include "pwr.h"            /**< 电源管理与休眠控制 */
#include "key.h"            /**< 按键业务逻辑 */
#include "led.h"            /**< LED 状态机驱动 */
#include "led_display.h"    /**< LED 电量显示 */
#include "charg.h"          /**< 充电检测业务逻辑 */
#include "ws2812_hal.h"     /**< WS2812 硬件抽象层 */
#include "ws2812.h"         /**< WS2812 驱动 */
#include "ws2812_effects.h" /**< WS2812 特效控制 */
#include "ws2812_effects_config.h" /**< WS2812 特效配置 */

/*============================================================================*/
/*                          全局变量声明                                        */
/*============================================================================*/

/**
 * @brief 系统主状态机实例
 * @details 由 fsm 中间件管理，在 main.c 中定义，业务模块通过此实例切换状态和分发事件。
 * @see    fsm_init, fsm_dispatch_event, fsm_set_state
 */
extern fsm_t my_fsm;

/**
 * @brief 系统电池电压（mV）
 * @details 由 ADC 模块周期性更新，各业务模块通过读取此变量获取当前电压值。
 * @note   单位：mV，典型范围 2500 ~ 4200 mV
 */
extern uint16_t System_BatVoltage;

/*============================================================================*/
/*                          状态枚举定义                                        */
/*============================================================================*/

/**
 * @brief 系统状态枚举
 * @details 定义系统运行的全部状态，与 FSM 状态处理函数表一一对应。
 *          枚举值作为状态机索引，不可随意打乱顺序。
 * @note   STATE_COUNT 必须等于状态处理函数表 my_state_table 的数组大小
 */
typedef enum {
    STATE_IDLE,       /**< 空闲/休眠状态：按键唤醒后可查看电量或启动 WS2812 */
    STATE_ACTIVE,     /**< 工作状态：WS2812 特效运行中 */
    STATE_CHARG,      /**< 充电状态：充电器已插入，禁止 WS2812 运行 */
    STATE_ERROR,      /**< 错误状态：系统出现异常 */
    STATE_COUNT       /**< 状态总数（必须位于枚举末尾） */
} my_states_t;

/*============================================================================*/
/*                          事件枚举定义                                        */
/*============================================================================*/

/**
 * @brief 系统事件枚举
 * @details 定义所有可能触发状态切换的事件类型。
 *          由按键回调、充电检测等模块产生，通过 fsm_dispatch_event 分发。
 */
typedef enum {
    EVENT_START,           /**< 启动事件（如充电器插入） */
    EVENT_STOP,            /**< 停止事件（如充电器移除） */
    EVENT_FAULT,           /**< 故障事件 */
    EVENT_TIMEOUT,         /**< 超时事件 */
    EVENT_SINGLE_CLICK,    /**< 按键单击事件 */
    EVENT_DOUBLE_CLICK,    /**< 按键双击事件 */
    EVENT_LONG_CLICK       /**< 按键长按事件 */
} my_events_t;

/*============================================================================*/
/*                          状态处理函数声明                                    */
/*============================================================================*/

/**
 * @brief  空闲状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 * @note   该状态下：单击显示电量，双击检测低电量后休眠，长按启动 WS2812
 */
void state_idle_handler(fsm_t * fsm, uint8_t event);

/**
 * @brief  工作状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 * @note   该状态下：双击切换特效，长按关闭 WS2812 返回空闲状态
 */
void state_active_handler(fsm_t * fsm, uint8_t event);

/**
 * @brief  充电状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 * @note   该状态下：EVENT_START 禁用休眠和 WS2812、开启 ADC 周期采样；
 *                  EVENT_STOP 恢复休眠、关闭 LED
 */
void state_charg_handler(fsm_t * fsm, uint8_t event);

/**
 * @brief  错误状态处理函数
 * @param  fsm    状态机实例指针
 * @param  event  触发的事件值
 */
void state_error_handler(fsm_t * fsm, uint8_t event);

#endif /* MAIN_H */
