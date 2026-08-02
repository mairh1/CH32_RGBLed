# 按键驱动

单按键（PB0）检测驱动，基于 multi_button 中间件。仅负责硬件初始化与按键对象绑定；事件回调由应用层 `app/key/app_key` 注册。

## 文件
- `key.h/.c` — GPIO 初始化、电平读取、multi_button 对象绑定与回调注册
- `_key_priv.h` — 按键驱动私有定义

## API
- `KEY_Init()` — 初始化 GPIO + button 对象
- `KEY_Attach(event, cb)` — 注册事件回调（应用层调用）

## 配置
- 引脚：PB0，上拉输入 IPU，低有效
- EXTI0（STOP 唤醒用，由 driver/pwr 配置）

## 硬件依赖
GPIO PB0。multi_button 由 TIM2 10ms tick 驱动（`button_ticks()` 在 `TIM2_IRQHandler` 调用）。
