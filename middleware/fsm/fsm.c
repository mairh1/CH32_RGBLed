/**
 * @file    fsm.c
 * @brief   轻量级有限状态机模块实现
 * @version 2.1.0
 * @date    2026-07-31
 * @author  Maiooo
 */

#include "fsm.h"

/**
 * @brief  初始化状态机
 */
fsm_status_t fsm_init(fsm_t *fsm, uint8_t initial_state,
                      const fsm_state_handler_t *state_table,
                      uint8_t state_count, void *user_data)
{
    if ((fsm == NULL) || (state_table == NULL))
    {
        return FSM_ERR_NULL_PTR;
    }

    fsm->current_state = initial_state;
    fsm->state_count   = state_count;
    fsm->state_table   = state_table;
    fsm->user_data     = user_data;

    return FSM_OK;
}

/**
 * @brief  分发事件到状态机
 * @details 对 current_state 做边界检查，防止越界访问状态表
 */
fsm_status_t fsm_dispatch_event(fsm_t *fsm, uint8_t event)
{
    if ((fsm == NULL) || (fsm->state_table == NULL))
    {
        return FSM_ERR_NULL_PTR;
    }

    /* 边界检查：状态值必须在状态表范围内 */
    if (fsm->current_state >= fsm->state_count)
    {
        return FSM_ERR_NO_HANDLER;
    }

    fsm_state_handler_t handler = fsm->state_table[fsm->current_state];

    if (handler == NULL)
    {
        return FSM_ERR_NO_HANDLER;
    }

    handler(fsm, event);
    return FSM_OK;
}

/**
 * @brief  获取当前状态
 */
uint8_t fsm_get_state(const fsm_t *fsm)
{
    if (fsm == NULL)
    {
        return 0;
    }
    return fsm->current_state;
}

/**
 * @brief  强制设置状态（用于错误恢复等特殊场景）
 */
fsm_status_t fsm_set_state(fsm_t *fsm, uint8_t new_state)
{
    if (fsm == NULL)
    {
        return FSM_ERR_NULL_PTR;
    }

    fsm->current_state = new_state;
    return FSM_OK;
}
