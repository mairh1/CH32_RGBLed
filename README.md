# CH32L103F8U 嵌入式项目

基于 WCH CH32L103F8U6（RISC-V）单片机的电池管理设备固件。项目使用 MounRiver Studio（MRS）维护和构建，当前生产固件版本为 `V2.1.0`。

## 项目结构

```text
├── User/                  # 程序入口、系统初始化和中断入口
├── app/                   # 应用业务层
│   ├── charging/          # 充电检测与充电显示业务
│   ├── key/               # 按键事件路由
│   ├── led_display/       # 电量及状态显示策略
│   ├── power/             # 电源管理、低功耗和电池策略
│   └── system/            # 应用初始化、主循环和系统状态
├── bsp/                   # 板级支持包：引脚、时钟和中断优先级
├── config/                # 芯片、时钟、功能和电源参数配置
├── driver/                # 底层硬件驱动
│   ├── adc/               # ADC 电池电压采样
│   ├── charg/             # 充电器插入检测
│   ├── key/               # 按键 GPIO
│   ├── led/               # 指示灯状态管理
│   ├── pwr/               # STOP 低功耗和唤醒
│   ├── tim/               # TIM2 系统心跳
│   └── ws2812/            # WS2812 灯带及特效
├── middleware/            # 通用软件组件
│   ├── fsm/               # 有限状态机
│   └── multi_button/      # 按键消抖与事件检测
├── Peripheral/            # WCH 官方外设库，原则上不修改
├── Core/                  # RISC-V 核心支持
├── Startup/               # 启动汇编
├── Ld/                    # 链接脚本
├── Debug/                 # 调试支持
├── Doc/                   # 项目架构和引脚文档
└── obj/                   # MRS 编译输出，不提交到版本库
```

## 软件架构

模块按职责分层，公共配置由 `config/` 提供：

```text
User
├── bsp ────────> driver ────────> Peripheral
└── app ────────> driver
       └───────> middleware

config/ 为 bsp、app、driver 和 middleware 提供公共配置。
```

- `User` 负责程序入口和中断入口，不承载业务逻辑。
- `bsp` 负责板级资源组合，包括时钟、引脚、外设初始化和中断优先级。
- `app` 负责状态机、电源策略、充电处理、按键路由和显示编排。
- `driver` 负责具体硬件访问；`middleware` 仅提供可复用的软件能力。
- `Peripheral` 为 WCH 官方库，项目层通过驱动和 BSP 使用，不直接修改其实现。

## 启动与运行流程

`User/main.c` 按以下顺序完成启动：

```text
BSP_Init()
    → App_Init()
        → 注册 TIM2 tick 和 STOP 唤醒回调
        → 初始化 FSM、按键和上电电池自检
    → BSP_Start()
        → 启动 TIM2 10 ms 系统心跳
    → while (1) { App_Run(); }
```

TIM2 启动前必须完成应用层 tick 回调注册。STOP 唤醒 EXTI ISR 只清中断并置位事件；WFI 返回后由线程上下文调用 `BSP_RestoreAfterStop()` 恢复系统时钟、板级外设和系统心跳，避免在 ISR 中执行阻塞恢复或重复注册回调。

## 目标与构建

项目配置位于 `CH32L103F8U.wvproj`，链接脚本为 `Ld/Link.ld`。

| 项目 | 配置 |
| --- | --- |
| 目标芯片 | WCH CH32L103F8U6 |
| 内核 | 32 位 RISC-V（RV32） |
| 存储器 | Flash 64 KiB，SRAM 20 KiB |
| 系统时钟 | 96 MHz，HSI + PLL |
| 系统心跳 | TIM2，10 ms（100 Hz） |
| 调试串口 | 115200 baud |
| C 语言标准 | GNU11 |
| 生产日志 | `APP_DEBUG=0`，BSP 不初始化调试串口 |
| IDE | MounRiver Studio（MRS） |
| 输出目录 | `obj/` |

构建步骤：

1. 使用 MRS 打开 `CH32L103F8U.wvproj`。
2. 选择项目构建配置并执行 Build。
3. 在 `obj/` 中生成 ELF、HEX 等构建产物。
4. 连接 WCH-Link 后，根据实际目标确认无误再执行下载或调试。

## 功能概览

- 电池电压 ADC 采样和电量分级显示。
- 充电器插入/移除检测及充电状态显示。
- 按键消抖、短按/长按事件处理。
- WS2812 灯带控制和非阻塞特效更新。
- 空闲超时进入 STOP，按键或充电器事件唤醒。
- IDLE、ACTIVE、CHARG、ERROR 状态机管理。

## 开发约定

- 文件名使用小写字母和下划线。
- 函数使用 `Module_Function` 命名格式。
- 全局变量使用 `g_` 前缀，静态文件级变量使用 `s_` 前缀。
- 使用 4 空格缩进和 K&R 大括号风格。
- 禁止在 ISR 中执行 `printf`、延时或其他阻塞操作。
- 避免 `malloc/free`、递归和未验证的硬件等待。
- `Peripheral/`、启动文件和官方系统文件保持原样；项目扩展应放在 `bsp/`、`driver/` 或 `app/` 中。

更详细的模块职责和状态机说明见 [`Doc/architecture.md`](Doc/architecture.md)，引脚定义见 [`Doc/pinmap.md`](Doc/pinmap.md)。

## 版本

- 固件版本：`V2.1.0`（定义于 `config/config_global.h`）
- 项目类型：MRS C 工程，无 RTOS
