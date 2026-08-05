# ADC 驱动

电池电压采样驱动，基于 ADC1 + DMA，使用 ADC_VREF_MV 指定的固定参考电压进行换算。

## 文件
- `adc.h/.c` — ADC1/GPIO/DMA 配置、采样、校准和电压换算实现
- `_adc_priv.h` — DMA 通道、采样缓冲区和内部超时等驱动私有定义

## API
- `ADC_InitPeripheral()` — 完整初始化
- `ADC_GetVoltage()` — 获取电池电压（mV，使用 ADC_VREF_MV 参考值，超时返回 0）
- `ADC_SetEnablePin(state)` — 控制 PA10 前端使能
- `ADC_GetChannelValue(channel)` — 单次阻塞采样任意通道

## 配置
- 采样通道：ADC1_CH1（PA1，经 2:1 分压，软件 ×2 还原）
- EN 引脚：PA10（高有效）
- 缓冲区：10 样本，去极值均值
- 参考电压：ADC_VREF_MV（当前为 3000mV）

## 硬件依赖
ADC1、DMA1_Channel1、GPIO PA1/PA10。中断 DMA1_Channel1_IRQn（0/1）。
