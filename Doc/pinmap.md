# 引脚分配

CH32L103F8U6（48 引脚）本板引脚分配。本文件用于交叉核对；板级参考表见 `bsp/bsp_pinmap.h`，运行时实际使用的引脚宏定义在各驱动头文件中。修改引脚后须同步更新相关驱动和本文档。

## 外设引脚

| 引脚 | 功能 | 模式 | 所属模块 |
|------|------|------|----------|
| PA1  | 电池电压采样（ADC1_CH1，经 2:1 分压） | 模拟输入 | driver/adc |
| PA2  | 指示 LED1 | 推挽输出 50MHz | driver/led |
| PA3  | 指示 LED2 | 推挽输出 50MHz | driver/led |
| PA4  | 指示 LED3 | 推挽输出 50MHz | driver/led |
| PA5  | 指示 LED4 | 推挽输出 50MHz | driver/led |
| PA6  | WS2812 电源控制 | 推挽输出 50MHz | driver/ws2812 |
| PA7  | 充电器检测（低有效） | 上拉输入 IPU | driver/charg |
| PA8  | WS2812 数据（TIM1_CH1） | 复用推挽 | driver/ws2812 |
| PA9  | 调试串口 USART1_TX | 复用推挽 | Debug |
| PA10 | ADC 前端使能（高有效） | 推挽输出 10MHz | driver/adc |
| PB0  | 按键（低有效） | 上拉输入 IPU | driver/key |

## 中断资源

| 中断 | 优先级(抢占/子) | 用途 |
|------|-----------------|------|
| TIM2_IRQn | 0/0 | 系统 10ms 心跳（按键扫描/LED/充电/休眠计时/特效 tick） |
| DMA1_Channel1_IRQn | 0/1 | ADC DMA 传输完成 |
| DMA1_Channel5_IRQn | 0/2 | WS2812 DMA 传输完成 |
| EXTI0_IRQn | 0/3 | 按键 STOP 唤醒 |
| EXTI9_5_IRQn | 0/3 | 充电器插入 STOP 唤醒 |

NVIC 优先级分组：`NVIC_PriorityGroup_1`（1 位抢占 + 3 位子优先级）。

## 时钟

- 系统时钟 96MHz（HSI/2 × 12），配置于 `User/system_ch32l103.c`（`SYSCLK_FREQ_96MHz_HSI`）
- HCLK = 96MHz，PCLK2 = 96MHz，PCLK1 = 48MHz
- TIM2 心跳：96MHz / 9600 / 100 = 100Hz = 10ms
- WS2812：TIM1 8MHz（96MHz/12），周期 10 拍 = 1.25us（800kHz）
