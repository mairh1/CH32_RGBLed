/**
 * @file    app_init.h
 * @brief   应用层统一初始化与主循环入口
 * @details App_Init() 完成应用层模块初始化与回调注册；
 *          App_Run() 执行单轮主循环调度。
 * @note    由 User/main.c 调用。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 */

#ifndef APP_INIT_H
#define APP_INIT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  应用层初始化
 * @details 注册唤醒/tick 回调，初始化 FSM 和按键事件，并执行上电电池自检。
 *          调用前必须已完成 BSP_Init()；调用后由 BSP_Start() 启动心跳。
 */
void App_Init(void);

/**
 * @brief  应用层主循环单轮调度
 * @details 在 User/main.c 的 while(1) 中调用。依次执行：
 *          唤醒恢复、休眠进入、按键轮询、LED 状态机、充电检测、
 *          WS2812 特效更新、ACTIVE 电池检测
 */
void App_Run(void);

#ifdef __cplusplus
}
#endif
#endif /* APP_INIT_H */
