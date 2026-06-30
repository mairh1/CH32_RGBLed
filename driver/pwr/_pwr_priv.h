/**
 * @file    _pwr_priv.h
 * @brief   电源管理驱动私有定义（仅供 driver/pwr/ 内部使用）
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-26
 */

#ifndef PWR_PRIV_H
#define PWR_PRIV_H

#ifdef __cplusplus
extern "C" {
#endif

/* ═══════════════════════════════════════════════════
 *  USB-PD 低功耗配置（内部使用）
 * ═══════════════════════════════════════════════════ */
#define USBPD_CC_DISABLE_BIT    (0x01U << 1)  /**< CC1/CC2 bit1 置低以切断 USB-PD 供电 */

#ifdef __cplusplus
}
#endif
#endif /* PWR_PRIV_H */
