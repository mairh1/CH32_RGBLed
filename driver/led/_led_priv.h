/**
 * @file    _led_priv.h
 * @brief   LED 驱动私有定义（仅供 driver/led/ 内部使用）
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-07-31
 */

#ifndef LED_PRIV_H
#define LED_PRIV_H

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════════════════════════════════════════════════
 *  内部常量
 * ═══════════════════════════════════════════════════ */
#define LED_TICK_MS         10U   /**< 每 tick 对应毫秒数（TIM2 10ms 心跳） */

#ifdef __cplusplus
}
#endif
#endif /* LED_PRIV_H */
