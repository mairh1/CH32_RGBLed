# ADC 驱动

电池电压采样驱动，基于 ADC1 + DMA，使用内部 VREFINT 反算真实 VDDA。

## 文件
- `adc_hal.h/.c` — 硬件抽象层（GPIO/ADC/DMA 配置、单通道阻塞采样、DMA 中断）
- `adc.h/.c` — 业务层（DMA 启停、校准、去极值均值、电压换算）

## API
- `adc_init_peripheral()` — 完整初始化
- `adc_get_voltage()` — 获取电池电压（mV，VREFINT 校准，超时返回 0）
- `adc_set_enable_pin(state)` — 控制 PA10 前端使能
- `adc_get_channel_value(ch)` — 单次阻塞采样任意通道

## 配置
- 采样通道：ADC1_CH1（PA1，经 2:1 分压，软件 ×2 还原）
- EN 引脚：PA10（高有效）
- 缓冲区：10 样本，去极值均值
- VREFINT：通道 17，标称 1200mV

## 硬件依赖
ADC1、DMA1_Channel1、GPIO PA1/PA10。中断 DMA1_Channel1_IRQn（0/1）。
