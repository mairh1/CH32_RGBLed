/**
 * @file pwr.h
 * @brief 电源管理模块头文件（休眠/唤醒控制）
 * @author Maiooo
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#ifndef PWR_H
#define PWR_H

#include "main.h"

/**
 * @brief 休眠定时器阈值
 * @note 休眠定时时间 = 10ms(TIM2中断定时) * 500 = 5s
 */
#define SLEEP_TIMER 10 * 100

extern bool SLEEP_WAKE_FLAG;           // 休眠唤醒标志位
extern FunctionalState SLEEP_TIMER_SWITCH_FLAG;   // 休眠计时器开关标志
extern uint32_t SLEEP_TIMER_CNT;       // 休眠计数值

/**
 * @brief EXTI0中断初始化（按键唤醒）
 * @note 配置按键引脚为上拉输入，配置外部中断为下降沿触发
 */
void EXTI_KEY_INT_Init(void);

/**
 * @brief EXTI0中断去初始化
 * @note 恢复按键引脚为上拉输入模式，关闭外部中断
 */
void EXTI_KEY_INT_DeInit(void);

/**
 * @brief 进入STOP休眠模式
 * @note 根据系统状态控制休眠计时器，达到设定时间后进入低功耗模式
 */
void SYSTEM_Enter_Stop_Mode(void);

/**
 * @brief 休眠唤醒回调函数
 * @note 处理唤醒后的系统恢复操作，包括ADC重新初始化和电压检测
 */
void SYSTEM_Sleep_Wake_Callback(void);

/**
 * @brief 显示电池当前电量
 * @param Value 电池电压数据
 */
void Display_Current_Power(uint16_t Value);

/**
 * @brief 充电模式下显示电池当前电量
 * @param Value 电池电压数据
 */
void Display_Charging_Battery_Voltage(uint16_t Value);


void SET_All_GPIO_IPD(void);
#endif
