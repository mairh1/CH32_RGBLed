/**
 * @file    main.c
 * @brief   程序入口 — 仅做调用编排
 * @details 本文件禁止包含业务逻辑、寄存器操作、外设初始化等具体代码。
 *          所有具体工作下沉到 bsp/ 或 app/ 层。
 * @author  Maiooo
 * @version 2.1.0
 * @date    2026-07-31
 */

/* 1. 本模块头文件 */
#include "main.h"

/* 2. 项目内其他模块 */
#include "bsp_init.h"
#include "app_init.h"

/**
 * @brief  初始化失败后的安全停机
 * @details 不启动应用与系统心跳，CPU 仅等待复位。
 */
static void Main_FailSafe(void)
{
    while (1)
    {
        __WFI();
    }
}

/**
 * @brief  程序入口
 * @retval 0 (理论不会返回)
 */
int main(void)
{
    /* 板级初始化（NVIC、时钟、调试串口、外设与 TIM2 配置） */
    if (BSP_Init() != BSP_STATUS_OK)
    {
        Main_FailSafe();
    }

    /* 应用层初始化（FSM、回调注册、上电自检） */
    App_Init();

    /* 所有应用回调注册后启动 TIM2 心跳。 */
    BSP_Start();

    /* 主循环 */
    while (1)
    {
        App_Run();
    }
}
