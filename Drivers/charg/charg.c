/**
 * @file    charg.c
 * @brief   充电检测业务逻辑层实现
 * @details 实现基于充电检测 HAL 层的上层业务逻辑，包括：
 *          - 充电器插入/移除状态检测
 *          - FSM 状态机事件分发（充电开始/停止）
 *          - 系统模式切换（IDLE ? CHARG）
 *          - LED 指示灯控制
 *          - 定时触发 ADC 电池电压采样
 *          - 充电模式下的电量刷新显示
 *          本文件不包含底层寄存器操作，所有硬件访问通过 charg_hal.h 完成。
 *          依赖 FSM 状态机（my_fsm）、LED 驱动（MultiLed_xxx）、
 *          ADC 采样（ADC_Get_Voltage）及电量显示函数。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 * @copyright Copyright (c) 2026
 */

#include "charg.h"
#include "main.h"
#include "led_display.h"

/*============================================================================*/
/*                          全局变量定义区域                                    */
/*============================================================================*/

/**
 * @brief 充电检测全局实例
 * @note  初始状态：State = RESET（充电器未插入），
 *         Tick_Flag = RESET（采样未使能），Tick_Cnt = 0
 */
charg_t CHARG = {RESET, RESET, 0};

/*============================================================================*/
/*                          业务函数实现                                        */
/*============================================================================*/

/**
 * @brief  检查充电状态并处理相关事件
 * @details 每个主循环周期调用一次，根据当前充电状态执行不同的检测逻辑：
 *
 *          **充电器已插入状态（CHARG.State == SET）：**
 *          -# 检测引脚电平：高电平表示充电器已移除
 *          -# 充电器移除处理流程：
 *             a. 切换状态为 RESET
 *             b. 先触发 FSM 充电停止事件（EVENT_STOP），执行清理工作
 *             c. 再切换 FSM 状态至 IDLE
 *             d. 关闭所有 LED 指示灯
 *             e. 清零 Tick 计数器
 *             f. 提前返回（避免执行后续的电量刷新）
 *          -# Tick 计数达到阈值时（约 1 秒）：
 *             a. 清零 Tick 计数器
 *             b. 执行 ADC 采样更新全局电池电压
 *          -# 持续刷新充电模式下的电量显示
 *
 *          **充电器未插入状态（CHARG.State == RESET）：**
 *          -# 检测引脚电平：低电平表示充电器已插入
 *          -# 充电器插入处理流程：
 *             a. 切换状态为 SET
 *             b. 先切换 FSM 状态至 CHARG（状态进入）
 *             c. 再触发 FSM 充电开始事件（EVENT_START）
 *
 * @param  无
 * @retval 无
 * @note   Tick_Cnt 由 10ms 定时器中断服务中递增，阈值为 CHARG_TICK_THRESHOLD。
 *         引脚电平通过 HAL 层接口 CHARG_GPIO_ReadPin() 读取，而非直接操作 GPIO 寄存器。
 * @warning 本函数依赖以下全局资源，调用前必须确保已正确初始化：
 *          - my_fsm : 全局状态机实例
 *          - System_BatVoltage : 全局电池电压变量
 *          - MultiLed_On/Off : LED 驱动函数
 *          - ADC_Get_Voltage() : ADC 采样函数
 *          - display_charging_battery_voltage() : 电量显示函数
 * @see     CHARG_GPIO_ReadPin, fsm_dispatch_event, fsm_set_state
 */
void CHARG_Check_State(void)
{
    if (CHARG.State == SET)
    {
        if (CHARG_GPIO_ReadPin() == SET)
        {
            CHARG.State = RESET;

            fsm_dispatch_event(&my_fsm, EVENT_STOP);

            fsm_set_state(&my_fsm, STATE_IDLE);

            MultiLed_Off(LED_ID_1);
            MultiLed_Off(LED_ID_2);
            MultiLed_Off(LED_ID_3);
            MultiLed_Off(LED_ID_4);

            CHARG.Tick_Cnt = 0;

            return;
        }

        if (CHARG.Tick_Cnt == CHARG_TICK_THRESHOLD)
        {
            CHARG.Tick_Cnt = 0;

            System_BatVoltage = ADC_Get_Voltage();
        }

        display_charging_battery_voltage(System_BatVoltage);
    }
    else
    {
        if (CHARG_GPIO_ReadPin() == RESET)
        {
            CHARG.State = SET;

            fsm_set_state(&my_fsm, STATE_CHARG);

            fsm_dispatch_event(&my_fsm, EVENT_START);
        }
    }
}
