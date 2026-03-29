/**
 * @file fsm.c
 * @brief 轻量级有限状态机模块实现
 */

#include "fsm.h"

fsm_status_t fsm_init(fsm_t * fsm, uint8_t initial_state, const fsm_state_handler_t * state_table, void * user_data) {
    if (fsm == NULL || state_table == NULL) {
        return FSM_ERR_NULL_PTR;
    }

    fsm->current_state = initial_state;
    fsm->state_table = state_table;
    fsm->user_data = user_data;

    return FSM_OK;
}

fsm_status_t fsm_dispatch_event(fsm_t * fsm, uint8_t event) {
    if (fsm == NULL)
        return FSM_ERR_NULL_PTR;

    if (fsm->state_table == NULL)
        return FSM_ERR_NULL_PTR;

    // 将状态表指针转换为正确的函数指针数组类型
    const fsm_state_handler_t * table = (const fsm_state_handler_t *)fsm->state_table;

    // 获取当前状态的处理函数
    fsm_state_handler_t handler = table[fsm->current_state];

    if (handler != NULL) 
    {
        // 调用状态处理函数
        handler(fsm, event);
        return FSM_OK;
    } 
    else 
    {
        // 当前状态没有定义处理函数
        return FSM_ERR_INVALID_STATE;
    }
}

uint8_t fsm_get_state(const fsm_t * fsm) {
    if (fsm == NULL) {
        return 0; // 返回0作为错误值
    }
    return fsm->current_state;
}

fsm_status_t fsm_set_state(fsm_t * fsm, uint8_t new_state) {
    if (fsm == NULL) {
        return FSM_ERR_NULL_PTR;
    }

    fsm->current_state = new_state;
    return FSM_OK;
}
