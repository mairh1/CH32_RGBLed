# LED 驱动

4 颗指示 LED 状态机驱动（常亮/定时关闭/无限闪烁/指定次数闪烁）。电量显示策略在 `app/led_display/app_led_display`。

## 文件
- `led.h/.c` — GPIO 初始化、硬件状态控制与软件状态机管理
- `_led_priv.h` — LED 驱动私有定义

## API
- `LED_Init()` — 初始化
- `LED_Process()` — 状态机推进（主循环调用）
- `LED_TickIsr()` — 10ms tick 回调（TIM2 中断调用）
- `LED_GetTick()` — 获取当前 tick
- `LED_On()` / `LED_Off()` / `LED_OnFor()` / `LED_Blink()` / `LED_BlinkTimes()` — 显示控制

## 配置
- LED1~4：PA2~PA5，推挽输出 50MHz
- 时间基准：10ms tick（`LED_TickIsr` 由 TIM2 递增）

## 硬件依赖
GPIO PA2~PA5。
