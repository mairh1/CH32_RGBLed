# 定时器驱动

TIM2 系统 10ms 心跳定时器，中断内驱动各模块 tick 与应用层回调。

## 文件
- `tim.h/.c` — TIM2 初始化与中断服务函数

## API
- `TIM2_Config(period, prescaler)` — 配置 TIM2（period=100, prescaler=9600 → 10ms）
- `TIM2_Start()` — 启动已配置的 TIM2 更新中断
- `TIM2_RegisterTickCallback(cb)` — 注册应用层 10ms tick 回调
- `TIM2_IRQHandler()` — 中断服务（调用 `button_ticks()`、`LED_TickIsr()`、`CHARG_TickIsr()`、`ws2812_effects_timer_isr()` 和应用层 tick 回调）

## 配置
- 时钟：96MHz / 9600 / 100 = 100Hz = 10ms
- NVIC：TIM2_IRQn（0/0，最高）

## 硬件依赖
TIM2。中断内调用各模块 tick 函数，回调链禁止 printf/延时。
