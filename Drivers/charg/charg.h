/**
 * @file    charg.h
 * @brief   充电检测业务逻辑层头文件
 * @details 基于充电检测 HAL 层（charg_hal.h）的上层业务接口，提供：
 *          - 充电状态结构体定义（charg_t）
 *          - 充电检测状态机处理（CHARG_Check_State）
 *          - Tick 计数阈值配置
 *          本文件不包含底层寄存器操作，所有硬件访问通过 charg_hal.h 完成。
 *          本模块与 FSM 状态机、LED 控制、ADC 采样等模块协作，
 *          实现完整的充电器插入/移除检测与响应逻辑。
 * @author  Maiooo
 * @version 1.0.0
 * @date    2026-05-13
 * @copyright Copyright (c) 2026
 *
 * @par 架构说明
 *      - charg_hal.h / charg_hal.c : 硬件抽象层（GPIO、EXTI、中断服务）
 *      - charg.h / charg.c         : 业务逻辑层（状态管理、事件分发、系统联动）
 *      - 业务层通过 CHARG_GPIO_ReadPin() 访问硬件状态，
 *        不直接调用 GPIO_ReadInputDataBit() 等寄存器级函数。
 */

#ifndef CHARG_H
#define CHARG_H

#include "charg_hal.h"

/*============================================================================*/
/*                              宏定义配置区域                                  */
/*============================================================================*/

/**
 * @defgroup CHARG_Config  充电检测业务配置宏定义
 * @brief    充电检测业务逻辑参数
 * @{
 */

/**
 * @brief Tick 计数阈值
 * @note  Tick 由 10ms 定时器（TIM2）驱动，阈值为 100 表示约 1 秒触发一次 ADC 采样。
 *        充电状态下每隔此阈值触发一次电池电压 ADC 采样和电量刷新。
 */
#define CHARG_TICK_THRESHOLD    100U

/** @} */

/*============================================================================*/
/*                              类型定义区域                                    */
/*============================================================================*/

/**
 * @brief  充电状态结构体
 * @details 维护充电器的插入状态、采样使能标志和 Tick 计数，
 *          由 CHARG_Check_State() 函数在每个主循环周期中更新。
 */
typedef struct
{
    FlagStatus State;       /**< 充电状态：SET-充电器已插入, RESET-充电器已移除 */
    FlagStatus Tick_Flag;   /**< ADC 采样使能标志：SET-使能定时采样, RESET-停止采样 */
    uint32_t   Tick_Cnt;    /**< Tick 计数器，每 10ms 递增一次，达到阈值后触发 ADC 采样 */
} charg_t;

/*============================================================================*/
/*                          全局变量声明区域                                    */
/*============================================================================*/

/** @brief 充电检测全局实例 */
extern charg_t CHARG;

/*============================================================================*/
/*                          业务函数声明区域                                    */
/*============================================================================*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  检查充电状态并处理相关事件
 * @param  无
 * @retval 无
 * @note   每个主循环周期调用一次，执行以下逻辑：
 *
 *         **充电器已插入状态 (CHARG.State == SET):**
 *           - 检测到引脚变为高电平（充电器移除）时：
 *             1. 切换 CHARG.State = RESET
 *             2. 触发 FSM 停止充电事件 (EVENT_STOP)
 *             3. 切换 FSM 状态至 IDLE (STATE_IDLE)
 *             4. 关闭所有 LED 指示灯
 *             5. 清零 Tick 计数器
 *             6. 提前返回（跳过后续逻辑）
 *           - Tick 计数达到阈值时：
 *             1. 清零 Tick 计数器
 *             2. 触发 ADC 采样获取电池电压
 *           - 调用 display_charging_battery_voltage() 刷新电量显示
 *
 *         **充电器未插入状态 (CHARG.State == RESET):**
 *           - 检测到引脚变为低电平（充电器插入）时：
 *             1. 切换 CHARG.State = SET
 *             2. 切换 FSM 状态至 CHARG (STATE_CHARG)
 *             3. 触发 FSM 开始充电事件 (EVENT_START)
 *
 * @warning 本函数依赖全局状态机 my_fsm、LED 驱动 MultiLed_xxx、
 *          ADC 驱动 ADC_Get_Voltage 及电量显示函数 display_charging_battery_voltage。
 *          调用前需确保这些模块已正确初始化。
 * @see     CHARG_GPIO_ReadPin
 * @code
 *         while (1) {
 *             CHARG_Check_State();
 *         }
 * @endcode
 */
void CHARG_Check_State(void);

#ifdef __cplusplus
}
#endif

#endif /* CHARG_H */
