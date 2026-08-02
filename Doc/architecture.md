# 软件架构

依《CH32 系列单片机嵌入式 C 语言开发规范 v2.0》分层。

## 分层依赖

```text
启动调用（User/main.c）：
    BSP_Init() → App_Init() → BSP_Start() → while (1) { App_Run(); }

模块依赖（→ 表示依赖或调用）：
    User       → bsp
    User       → app
    bsp        → driver → Peripheral
    app        → driver
    driver/key、driver/tim → middleware
    app_power  → bsp（STOP 唤醒恢复）
    bsp、app、driver → config
```

`bsp` 负责板级资源组合，`app` 负责业务编排；二者均由 `User` 入口调度。`config` 为公共配置层，`middleware`（`fsm`、`multi_button`）为纯软件组件。

## 模块职责

### app/（业务逻辑层）
- `app_fsm` — 系统状态机（IDLE/ACTIVE/CHARG/ERROR），状态处理函数与事件分发
- `app_power` — 电池策略（低电休眠、ACTIVE 周期采样、上电自检）、STOP 进入/唤醒编排、共享状态定义
- `app_charging` — 充电器插入/移除检测、FSM 事件分发、充电显示编排
- `app_key` — 按键事件路由（ISR 置标志 → 主循环分发，避免 ISR printf）
- `app_led_display` — 电压→LED 映射、低电闪烁、充电电量指示（仅显示，不操纵休眠）
- `app_init` — 应用层统一初始化与主循环单轮调度
- `app_state` — 共享状态 extern 与访问函数声明

### bsp/（板级支持包）
- `bsp_init` — 板级初始化 `BSP_Init()`、心跳启动 `BSP_Start()`、STOP 恢复 `BSP_RestoreAfterStop()`
- `bsp_pinmap` — 全板引脚映射宏
- `bsp_irq_priority` — 中断优先级统一表

### driver/（底层驱动，每驱动独立子目录）
- `adc` — 电池电压采样（DMA + ADC 内部校准通道校准）
- `key` — 按键 GPIO + multi_button 绑定
- `led` — 4 颗指示 LED 状态机（常亮/定时关/闪烁）
- `charg` — 充电器检测 GPIO 状态访问
- `pwr` — STOP 模式硬件序列、EXTI 唤醒配置
- `tim` — TIM2 10ms 心跳；配置与启动分离，确保应用 tick 回调已注册后才启用中断
- `ws2812` — TIM1 PWM+DMA 驱动 + 特效引擎

### config/（全局配置宏）
- `config_global` — APP_DEBUG 开关、芯片型号、固件版本、通用宏
- `config_clock` — 时钟频率常量
- `config_power` — 休眠阈值、电池电压阈值
- `config_feature` — 功能裁剪总开关、日志宏

## 状态机

系统 FSM（`app_fsm`）4 态：

- **IDLE** → ACTIVE（长按，电量充足时）
- **ACTIVE** → IDLE（长按 / 低压自动关）
- IDLE/ACTIVE → CHARG（充电器插入）
- CHARG → IDLE（充电器移除）

事件由 `app_key`（按键）与 `app_charging`（充电器）产生，经 `App_Fsm_Dispatch` 分发。

## ISR 安全性

- `TIM2_IRQHandler`（driver/tim）依次调用 `button_ticks()`、`LED_TickIsr()`、`CHARG_TickIsr()`、`ws2812_effects_timer_isr()` 和应用层 tick 回调，回调链中禁止 printf/延时
- 按键 multi_button 回调运行在 TIM2 ISR 上下文，仅置位事件标志（`app_key`），由主循环 `App_Key_Poll` 消费并 printf/分发
- STOP 唤醒 EXTI ISR（driver/pwr、driver/charg）仅清除中断并调用轻量唤醒回调（置位 `g_sleep_wake_flag`）；WFI 返回后由线程上下文中的 `App_Power_WakeCallback` 恢复系统时钟和外设

## 解耦要点

- 消除「上帝头文件」`main.h`：各驱动公共头不 include `main.h`/`app/*.h`，按模块需要引入 `ch32l103.h`、配置头、中间件或其他驱动接口
- 驱动内部状态改 `static` + 访问函数（`LED_GetTick`、`CHARG_GetState`、`ws2812_get_brightness` 等）
- 应用层共享状态集中到 `app_state.h`
- WS2812 的 HAL 与上层 API 合并在 `driver/ws2812/ws2812.c`，通过 `_ws2812_priv.h` 访问驱动私有定义
- STOP 唤醒通过 `BSP_RestoreAfterStop()` 复位板级外设并恢复 TIM2 心跳，避免重新注册应用回调
