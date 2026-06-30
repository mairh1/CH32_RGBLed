/**
 * @file    main.h
 * @brief   程序入口头文件
 * @details 仅声明 main() 原型与版本信息。本文件不再包含任何驱动/中间件
 *          头文件（"上帝头文件"已拆分到 app/ 与 driver/ 各自的头文件）。
 * @author  Maiooo
 * @version 2.0.0
 * @date    2026-06-23
 *
 * This file is licensed under the terms of the WTFPL (Do What The F*** You Want To Public License).
 */

#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "config_global.h"

/**
 * @brief  程序入口
 * @retval int 本函数不应返回
 */
int main(void);

#ifdef __cplusplus
}
#endif
#endif /* MAIN_H */
