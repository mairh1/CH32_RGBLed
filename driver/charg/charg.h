/**
 * @file    charg.h
 * @brief   充电检测驱动头文件
 * @details 基于 CH32L103 的充电器插入/移除检测完整驱动接口，包含：
 *          - GPIO/EXTI 配置与中断
 *          - STOP 模式唤醒回调
 *          - 充电状态维护与定时计数
 * @note    依赖：ch32l103.h, config_power.h。不依赖任何 app/ 层头文件。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef CHARG_H
#define CHARG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32l103.h"
#include "config_power.h"

/* ═══════════════════════════════════════════════════
 *  GPIO 配置宏
 * ═══════════════════════════════════════════════════ */
#define CHARG_GPIO_CLK          RCC_PB2Periph_GPIOA   /**< 充电检测 GPIO 时钟 */
#define CHARG_GPIO_PIN          GPIO_Pin_7            /**< 充电检测 GPIO 引脚 */
#define CHARG_GPIO_PORT         GPIOA                 /**< 充电检测 GPIO 端口组 */

/* ═══════════════════════════════════════════════════
 *  EXTI 配置宏
 * ═══════════════════════════════════════════════════ */
#define CHARG_EXTI_LINE         EXTI_Line7            /**< 充电检测 EXTI 中断线 */
#define CHARG_PORT_SOURCE       GPIO_PortSourceGPIOA  /**< 充电检测 EXTI 端口源 */
#define CHARG_PIN_SOURCE        GPIO_PinSource7       /**< 充电检测 EXTI 引脚源 */

/** @brief 充电检测 EXTI 中断向量号（pwr 驱动也使用） */
#define CHARG_EXTI_LINE_IRQn    EXTI9_5_IRQn

/* ═══════════════════════════════════════════════════
 *  类型
 * ═══════════════════════════════════════════════════ */
/**
 * @brief 充电状态结构体
 */
typedef struct
{
    FlagStatus state;       /**< 充电状态：SET-已插入, RESET-已移除 */
    FlagStatus tick_flag;   /**< ADC 采样使能标志 */
    uint32_t   tick_cnt;    /**< Tick 计数器 */
} charg_t;

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/* --- 硬件抽象层 --- */

/**
 * @brief  初始化充电检测 GPIO
 * @details 配置 CHARG_GPIO_PIN 为上拉输入模式（IPU）
 */
void CHARG_GpioInit(void);

/**
 * @brief  初始化充电检测外部中断（用于 STOP 模式唤醒）
 * @details 配置 EXTI Line7 为下降沿触发中断
 */
void CHARG_ExtiIntInit(void);

/**
 * @brief  注册 STOP 唤醒回调
 * @param  cb  唤醒回调函数指针（由 app/pwr 层注册）
 */
void CHARG_SetWakeCallback(void (*cb)(void));

/**
 * @brief  读取充电检测引脚电平
 * @retval FlagStatus: SET-充电器已移除（高电平）, RESET-充电器已插入（低电平）
 */
FlagStatus CHARG_GpioReadPin(void);

/* --- 充电状态管理 --- */

/**
 * @brief  初始化充电检测驱动
 * @details 初始化充电检测 GPIO
 */
void CHARG_Init(void);

/**
 * @brief  充电定时中断回调
 * @details 由 TIM2 中断调用，当采样使能标志置位时递增 tick 计数
 */
void CHARG_TickIsr(void);

/**
 * @brief  获取充电器插入状态
 * @retval FlagStatus: SET-已插入, RESET-已移除
 */
FlagStatus CHARG_GetState(void);

/**
 * @brief  设置充电器插入状态
 * @param  state  SET-已插入, RESET-已移除
 */
void CHARG_SetState(FlagStatus state);

/**
 * @brief  获取采样使能标志
 * @retval FlagStatus: SET-使能, RESET-禁止
 */
FlagStatus CHARG_GetTickFlag(void);

/**
 * @brief  设置采样使能标志
 * @param  flag  SET-使能周期采样, RESET-禁止
 */
void CHARG_SetTickFlag(FlagStatus flag);

/**
 * @brief  获取 tick 计数值
 * @retval tick 计数
 */
uint32_t CHARG_GetTickCnt(void);

/**
 * @brief  设置 tick 计数值
 * @param  cnt  新的 tick 计数值
 */
void CHARG_SetTickCnt(uint32_t cnt);

/**
 * @brief  读取充电检测引脚电平（HAL 转发）
 * @retval FlagStatus: SET-已移除（高）, RESET-已插入（低）
 */
FlagStatus CHARG_ReadPin(void);

#ifdef __cplusplus
}
#endif
#endif /* CHARG_H */
