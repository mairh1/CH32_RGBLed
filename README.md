# CH32L103F8U 嵌入式项目

基于 WCH CH32L103F8U（RISC-V）单片机的电池管理设备固件。

## 目录结构

```
├── User/                  # MRS IDE 入口（main.c, ISR, 系统初始化）
├── app/                   # 业务逻辑层
│   ├── charging/          #   充电检测业务
│   ├── power/             #   电源管理与休眠
│   ├── key/               #   按键事件路由
│   ├── led_display/       #   LED 电量显示策略
│   └── system/            #   系统初始化、状态机、共享状态
├── bsp/                   # 板级支持包（引脚、时钟、中断优先级）
├── config/                # 全局配置宏
├── driver/                # 底层驱动（每驱动独立子目录）
│   ├── adc/               #   ADC 采样与电压转换
│   ├── charg/             #   充电器插入检测
│   ├── key/               #   按键 GPIO 驱动
│   ├── led/               #   LED 状态机管理
│   ├── pwr/               #   STOP 低功耗模式
│   ├── tim/               #   系统心跳定时器
│   └── ws2812/            #   WS2812 灯带驱动与特效
├── middleware/             # 中间件（纯软件通用库）
│   ├── fsm/               #   有限状态机框架
│   └── multi_button/      #   按键去抖与事件检测
├── Peripheral/            # WCH 官方外设库（不修改）
├── Core/                  # RISC-V 核心支持
├── Startup/               # 启动汇编
├── Ld/                    # 链接脚本
├── Debug/                 # 调试支持
├── Doc/                   # 项目文档
└── obj/                   # 编译输出
```

## 依赖方向

```
User → app → bsp → driver → Peripheral
              ↑        ↑
           config   middleware
```

- `User` 依赖 `app` 和 `bsp`
- `app` 依赖 `driver`、`bsp`、`middleware`、`config`
- `bsp` 依赖 `Peripheral` 和 `config`
- `driver` 依赖 `Peripheral`、`middleware` 和 `config`
- `middleware` 纯软件层，仅依赖标准库和 `config`

## 构建

使用 MounRiver Studio (MRS) IDE 打开项目，编译目标为 CH32L103F8U。

- 系统时钟：96MHz (HSI)
- 编译器：riscv-none-embed-gcc
- 架构：rv32imacxw

## 开发规范

本项目遵循 ch32-embedded-driver skill v2.0 规范：

- 文件名：全小写 + 下划线
- 函数命名：`Module_Function` 格式
- 全局变量：`g_` 前缀
- 静态全局：`s_` 前缀
- 缩进：4 空格，K&R 大括号
- 禁止：malloc/free、递归、中断中 printf、char 做数值运算

## 版本

- v2.0 — 按 skill v2.0 重构目录结构与代码规范 (2026-06-26)
