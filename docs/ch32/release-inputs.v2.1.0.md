# CH32_RGBled V2.1.0 发布输入

- 确认日期：2026-08-01
- Skill 规范基线：`7685ca5e0c3435c49c619516bdc572071a96fb7a`
- 发布类型：生产发布
- 固件版本：`V2.1.0`
- 板卡名称：`CH32_RGBled`
- 硬件版本：`V1.1.0`
- 目标器件：项目配置中的 `CH32L103F8U6`
- 用户授权：允许修改固件项目并补齐 HardwareContract、EvidenceLedger 与发布证据
- 烧录授权：未授权；任何烧录必须在执行边界再次即时确认

## 本次发布验收边界

本次软件发布门禁要求达到 V3：canonical contracts、正式静态门禁、公共头文件自包含检查、受控工具链编译/链接、MAP/size 检查、两次确定性构建、发布包哈希和 fresh-agent 原始记录哈希全部通过。

V4（烧录与启动）、V5（板上功能验收）和 V6（电气、时序、鲁棒性或耐久性）不在当前授权范围内，不能由本次 V3 结果替代。

## 生产构建配置

- 应用日志：`APP_DEBUG=0`
- WCH `Debug/debug.h` 的 `DEBUG` 保持厂商默认串口选择语义；生产镜像通过
  `APP_DEBUG=0` 与 BSP 条件编译移除应用日志和调试串口初始化，并在 MAP
  检查中确认 `printf`、`_write`、`USART_Printf_Init` 未被链接。
- 为保持现有代码生成行为，当前保留 MRS 的 `-O0 -g`；如用户另行选择 `-Os/-g0`，必须重新执行完整 RELEASE 门禁并生成新的发布证据。
- 受控编译器：`riscv-none-embed-gcc 8.2.0`
- 编译器 SHA-256：`154EFFF763D9480D3FDC946ED1423928C43C478498A48D95A534EE88F4BBD5EA`
- GNU Make SHA-256：`4B2EB22350228480D88ADC924D1C94B73E39EFAE365D78C8B8C45374AFD017F6`
