# 充电检测驱动

充电器插入/移除检测驱动。仅维护硬件状态与定时计数；充电业务逻辑（FSM 事件分发、显示编排）在 `app/charging/app_charging`。

## 文件
- `charg.h/.c` — GPIO/EXTI 配置、引脚电平读取、状态与定时计数访问、STOP 唤醒回调注册
- `_charg_priv.h` — 充电检测驱动私有状态定义

## API
- `CHARG_Init()` — 初始化充电检测驱动
- `CHARG_ReadPin()` — 读取充电器电平（SET 移除/RESET 插入）
- `CHARG_GetState()` / `CHARG_SetState()` — 充电状态访问
- `CHARG_GetTickFlag()` / `CHARG_SetTickFlag()`、`CHARG_GetTickCnt()` / `CHARG_SetTickCnt()` — 定时计数访问
- `CHARG_TickIsr()` — 10ms tick 回调（TIM2 中断调用）
- `CHARG_ExtiIntInit()` / `charg_exti_int_deinit()` — STOP 唤醒 EXTI 配置与去配置
- `CHARG_SetWakeCallback(cb)` — 注册唤醒回调

## 配置
- 引脚：PA7，上拉输入 IPU，低有效（充电器插入拉低）
- EXTI Line7 下降沿（STOP 唤醒），EXTI9_5_IRQn（0/3）

## 硬件依赖
GPIO PA7、EXTI Line7。
