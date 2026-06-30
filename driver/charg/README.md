# 充电检测驱动

充电器插入/移除检测驱动。仅维护硬件状态与定时计数；充电业务逻辑（FSM 事件分发、显示编排）在 `app/app_charging`。

## 文件
- `charg_hal.h/.c` — GPIO 初始化、EXTI 唤醒配置、引脚电平读取、STOP 唤醒回调注册
- `charg.h/.c` — 状态访问函数

## API
- `charg_init()` — 初始化 GPIO
- `charg_read_pin()` — 读取充电器电平（SET 移除/RESET 插入）
- `charg_get/set_state()` — 充电状态访问
- `charg_get/set_tick_flag()`、`charg_get/set_tick_cnt()` — 定时计数访问
- `charg_tick_isr()` — 10ms tick 回调（TIM2 中断调用）
- `charg_exti_int_init()` — STOP 唤醒 EXTI 配置
- `charg_hal_set_wake_callback(cb)` — 注册唤醒回调

## 配置
- 引脚：PA7，上拉输入 IPU，低有效（充电器插入拉低）
- EXTI Line7 下降沿（STOP 唤醒），EXTI9_5_IRQn（0/3）

## 硬件依赖
GPIO PA7、EXTI Line7。
