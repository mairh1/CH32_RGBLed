/**
 * @file    bsp_irq_priority.h
 * @brief   中断优先级统一表
 * @details 本板使用 NVIC_PriorityGroup_1：1 位抢占优先级 + 3 位子优先级。
 *          所有中断抢占优先级均为 0（同组不互相抢占），由子优先级仲裁。
 *          各驱动 NVIC_Init 中的优先级值须与本表保持一致。
 * @note    本文件仅作声明参考；实际优先级在各驱动 NVIC_Init 中设置。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef BSP_IRQ_PRIORITY_H
#define BSP_IRQ_PRIORITY_H

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════════════════════════════════════════════════
 *  中断优先级表（PriorityGroup_1: 抢占/子优先级）
 * ═══════════════════════════════════════════════════ */
#define IRQ_PRIO_TIM2           0, 0   /**< TIM2 系统心跳（最高） */
#define IRQ_PRIO_ADC_DMA        0, 1   /**< DMA1_Ch1 ADC 传输完成 */
#define IRQ_PRIO_WS2812_DMA     0, 2   /**< DMA1_Ch5 WS2812 传输完成 */
#define IRQ_PRIO_KEY_WAKE       0, 3   /**< EXTI0 按键 STOP 唤醒 */
#define IRQ_PRIO_CHARG_WAKE     0, 3   /**< EXTI9_5 充电器 STOP 唤醒 */

#ifdef __cplusplus
}
#endif
#endif /* BSP_IRQ_PRIORITY_H */
