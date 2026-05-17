/**
 * @file pwr.h
 * @brief 电源管理模块头文件（休眠/唤醒控制）
 * @details 提供系统休眠模式控制、按键唤醒中断配置、唤醒后恢复处理
 *          以及 GPIO 低功耗配置等功能。与 LED 显示模块解耦，
 *          电量显示功能移至 led_display.h 管理。
 * @author Maiooo
 * @version 1.1
 * @date 2026-05-14
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#ifndef PWR_H
#define PWR_H

#include "main.h"

/**
 * @defgroup PWR_MGMT 电源管理模块
 * @brief 系统休眠/唤醒控制、低功耗模式配置与中断管理
 * @{
 */

/**
 * @brief 休眠定时器阈值
 * @details 休眠定时时间 = 10ms(TIM2中断周期) * 500 = 5秒
 * @note SLEEP_TIMER 宏定义保持 ALL_CAPS 风格，与常量命名规范一致
 */
#define SLEEP_TIMER     (10 * 100)

/**
 * @name 全局休眠控制变量
 * @{
 */
extern bool             SleepWakeFlag;          /**< 休眠唤醒标志位，EXTI中断中置位，主循环中消费 */
extern FunctionalState  SleepTimerSwitchFlag;   /**< 休眠计时器开关标志，控制 TIM2 中断中的计数使能 */
extern uint32_t         SleepTimerCnt;          /**< 休眠计数值，达到 SLEEP_TIMER 阈值时触发休眠 */
/** @} */

/**
 * @brief EXTI0 中断初始化（按键唤醒）
 * @details 配置唤醒按键引脚为上拉输入模式，外部中断为下降沿触发，
 *          并设置 NVIC 中断优先级。
 * @note 按键引脚和中断线通过 main.h 中的 KEY_GPIO 宏定义配置
 */
void exti_key_int_init(void);

/**
 * @brief EXTI0 中断去初始化
 * @details 将按键引脚恢复为上拉输入模式，关闭外部中断功能，
 *          并在唤醒后打印调试信息。
 * @note 仅在唤醒回调中调用，用于清理唤醒中断配置
 */
void exti_key_int_deinit(void);

/**
 * @brief 进入 STOP 休眠模式
 * @details 根据系统当前状态（通过 fsm 状态机获取）控制休眠计时器：
 *          - STATE_IDLE 状态下使能休眠计数
 *          - 非 IDLE 状态下清零计数并禁止休眠
 *          超时后关闭 ADC、配置唤醒中断、进入 STOP_Mode_4 低功耗模式。
 * @note 休眠唤醒后系统将从 STOP 模式的下一条指令继续执行
 */
void system_enter_stop_mode(void);

/**
 * @brief 休眠唤醒回调函数
 * @details 处理唤醒后的系统恢复工作：
 *          1. 清除唤醒标志位
 *          2. 关闭按键 EXTI 中断
 *          3. 重新初始化充电检测 GPIO
 *          4. 关闭所有 EXTI 中断
 *          5. 重新初始化 ADC 并读取唤醒电压
 * @note 需在主循环中周期调用，确保唤醒后系统及时恢复
 */
void system_sleep_wake_callback(void);

/**
 * @brief 将所有 GPIO 设置为下拉输入模式
 * @details 为降低休眠功耗，将 GPIOA/GPIOB/GPIOC/GPIOD 所有引脚
 *          配置为下拉输入模式，同时禁用 SWJ 调试接口以减少漏电流。
 * @warning 调用后调试器可能断开连接，仅应在进入休眠前使用
 */
void set_all_gpio_ipd(void);

/** @} */

#endif /* PWR_H */
