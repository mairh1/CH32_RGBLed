/**
 * @file    app_key.h
 * @brief   应用层按键事件路由
 * @details 将 multi_button 中间件检测到的按键事件转换为系统 FSM 事件。
 *          由于 multi_button 的 button_ticks() 由 TIM2 中断调用，回调运行
 *          在 ISR 上下文，故回调仅置位事件标志，由主循环 App_Key_Poll()
 *          读取并分发，避免在 ISR 中调用 printf/fsm_dispatch。
 * @note    依赖：app_state.h, key.h, multi_button.h。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

#ifndef APP_KEY_H
#define APP_KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "app_state.h"

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化按键应用层
 * @details 初始化按键驱动并注册事件回调
 */
void App_Key_Init(void);

/**
 * @brief  按键事件轮询（主循环调用）
 * @details 读取 ISR 置位的事件标志，分发到 FSM 并打印日志
 */
void App_Key_Poll(void);

#ifdef __cplusplus
}
#endif
#endif /* APP_KEY_H */
