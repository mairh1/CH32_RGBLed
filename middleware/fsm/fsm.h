/**
 * @file    fsm.h
 * @brief   轻量级有限状态机模块头文件
 * @version 2.1.0
 * @date    2026-07-31
 * @author  Maiooo
 *
 * 使用说明：
 * 1. 用户需要定义自己的状态枚举(enum)和事件枚举(enum)。
 * 2. 为每个状态编写一个处理函数。
 * 3. 定义一个状态处理函数表（函数指针数组）。
 * 4. 使用 fsm_init() 初始化状态机。
 * 5. 在主循环或中断中，通过 fsm_dispatch_event() 分发事件。
 */

#ifndef FSM_H
#define FSM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>   /* NULL */

/* ═══════════════════════════════════════════════════
 *  状态机返回码
 * ═══════════════════════════════════════════════════ */
typedef enum {
    FSM_OK = 0,         /**< 成功 */
    FSM_ERR_NULL_PTR,   /**< 空指针错误 */
    FSM_ERR_NO_HANDLER  /**< 当前状态无处理函数 */
} fsm_status_t;

/* ═══════════════════════════════════════════════════
 *  类型定义
 * ═══════════════════════════════════════════════════ */

/** @brief 状态机结构体前向声明 */
typedef struct fsm_t fsm_t;

/** @brief 状态处理函数类型 */
typedef void (*fsm_state_handler_t)(fsm_t *fsm, uint8_t event);

/**
 * @brief 状态机结构体
 * @note  state_count 由 fsm_init 记录，用于运行时边界检查，防止越界访问状态表
 */
struct fsm_t {
    uint8_t current_state;                  /**< 当前状态值（来自用户定义的枚举） */
    uint8_t state_count;                    /**< 状态处理函数表长度（边界检查用） */
    const fsm_state_handler_t *state_table; /**< 状态处理函数表 */
    void *user_data;                        /**< 用户私有数据指针（可选） */
};

/* ═══════════════════════════════════════════════════
 *  API 声明
 * ═══════════════════════════════════════════════════ */

/**
 * @brief  初始化状态机
 * @param  fsm           状态机实例指针
 * @param  initial_state 初始状态值
 * @param  state_table   状态处理函数表（数组）
 * @param  state_count   状态处理函数表长度（通常为用户枚举的 STATE_COUNT 哨兵）
 * @param  user_data     用户私有数据指针（可选，设为 NULL）
 * @retval fsm_status_t  状态码
 */
fsm_status_t fsm_init(fsm_t *fsm, uint8_t initial_state,
                      const fsm_state_handler_t *state_table,
                      uint8_t state_count, void *user_data);

/**
 * @brief  分发事件到状态机
 * @param  fsm    状态机实例指针
 * @param  event  事件值
 * @retval fsm_status_t 状态码
 */
fsm_status_t fsm_dispatch_event(fsm_t *fsm, uint8_t event);

/**
 * @brief  获取当前状态
 * @param  fsm 状态机实例指针
 * @retval uint8_t 当前状态值
 */
uint8_t fsm_get_state(const fsm_t *fsm);

/**
 * @brief  强制设置状态（用于错误恢复等特殊场景）
 * @param  fsm       状态机实例指针
 * @param  new_state 新状态值
 * @retval fsm_status_t 状态码
 */
fsm_status_t fsm_set_state(fsm_t *fsm, uint8_t new_state);

#ifdef __cplusplus
}
#endif
#endif /* FSM_H */
