/**
 * @file    app_fsm.h
 * @brief   应用层系统状态机
 * @details 定义系统状态/事件枚举（在 app_state.h）、FSM 实例与状态处理函数。
 *          负责按键事件、充电事件驱动的状态切换与 WS2812/LED 编排。
 * @note    依赖：app_state.h, fsm.h, ws2812_effects.h 等。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#ifndef APP_FSM_H
#define APP_FSM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "app_state.h"

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化系统状态机
 * @details 初始化 FSM 实例为 STATE_IDLE
 */
void App_Fsm_Init(void);

/**
 * @brief  分发事件到系统状态机
 * @param  event  事件值（app_event_t）
 */
void App_Fsm_Dispatch(uint8_t event);

/**
 * @brief  获取当前系统状态
 * @retval app_state_t 当前状态
 */
app_state_t App_Fsm_GetState(void);

/**
 * @brief  强制设置系统状态
 * @param  state  新状态值
 */
void App_Fsm_SetState(app_state_t state);

/* ═══════════════════════════════════════════════════
 *  状态处理函数（供状态表注册，亦可被外部引用）
 * ═══════════════════════════════════════════════════ */
void App_Fsm_StateIdle(fsm_t *fsm, uint8_t event);
void App_Fsm_StateActive(fsm_t *fsm, uint8_t event);
void App_Fsm_StateCharg(fsm_t *fsm, uint8_t event);
void App_Fsm_StateError(fsm_t *fsm, uint8_t event);

#ifdef __cplusplus
}
#endif
#endif /* APP_FSM_H */
