# WS2812 驱动

基于 TIM1 PWM + DMA 驱动 WS2812 LED 灯串（8 颗），含特效引擎。

## 文件
- `ws2812.h/.c` — GPIO/TIM1 PWM/DMA 配置、DMA 中断、HSV 颜色设置、帧刷新和电源时序
- `_ws2812_priv.h` — 驱动私有头（DMA 缓冲区/完成通知，仅供本目录）
- `ws2812_effects.h/.c` — 特效引擎（静态/呼吸/彩虹/追逐/随机闪烁/波浪/渐变）
- `ws2812_effects_config.h/.c` — 预置特效参数、样式/亮度访问函数

## API（主要）
- `ws2812_init()` — 初始化
- `ws2812_set_hsv/set_all_hsv/clear_all()` — 颜色设置
- `ws2812_update()` — 刷新显示
- `ws2812_power_on_sequence()` / `ws2812_power_off_sequence()` — 电源时序
- `ws2812_effects_init/update/start/stop/pause()` — 特效控制
- `ws2812_effects_adjust_brightness(delta)` — 亮度增量调整
- `ws2812_effects_timer_isr()` — 10ms tick 回调
- `ws2812_switch_style/get_style/set_style/cycle_next_style()` — 样式管理
- `ws2812_get/set_brightness()` — 亮度访问

## 配置
- 数据引脚：PA8（TIM1_CH1，复用推挽）
- 电源引脚：PA6（推挽输出）
- 时序：TIM1 8MHz，周期 10 拍 = 1.25us（800kHz），T0H=3/T1H=7
- LED 数：8（GRB 顺序，MSB 先发）
- DMA：DMA1_Channel5（0/2）

## 硬件依赖
TIM1、DMA1_Channel5、GPIO PA6/PA8。
