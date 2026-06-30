# LED 驱动

4 颗指示 LED 状态机驱动（常亮/定时关闭/无限闪烁/指定次数闪烁）。电量显示策略在 `app/app_led_display`。

## 文件
- `led_hal.h/.c` — GPIO 初始化与硬件层状态控制
- `led.h/.c` — 软件状态机管理器

## API
- `multi_led_init()` — 初始化
- `multi_led_process()` — 状态机推进（主循环调用）
- `led_tick_isr()` — 10ms tick 回调（TIM2 中断调用）
- `led_get_tick()` — 获取当前 tick
- `multi_led_on/off/on_for/blink/blink_times()` — 显示控制

## 配置
- LED1~4：PA2~PA5，推挽输出 50MHz
- 时间基准：10ms tick（`led_tick_isr` 由 TIM2 递增）

## 硬件依赖
GPIO PA2~PA5。
