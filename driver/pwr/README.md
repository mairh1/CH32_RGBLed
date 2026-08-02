# 电源管理驱动

STOP 模式低功耗硬件控制驱动。休眠定时器逻辑与唤醒后外设恢复由应用层 `app/power/app_power` 编排。

## 文件
- `pwr.h/.c` — STOP 硬件进入序列、按键/充电器 EXTI 唤醒配置、GPIO 低功耗配置
- `_pwr_priv.h` — 电源管理驱动私有定义

## API
- `pwr_enter_stop_hw()` — 执行 STOP 硬件序列（GPIO IPD、USBPD 切断、EXTI 唤醒源、WFI）
- `exti_key_int_init/deinit()` — 按键 EXTI0 唤醒配置/去配置
- `charg_exti_int_deinit()` — 充电器 EXTI 唤醒去配置
- `set_all_gpio_ipd()` — 全 GPIO 下拉输入（降漏电）
- `PWR_SetKeyWakeCallback(cb)` — 注册按键唤醒回调

## 配置
- 按键唤醒：EXTI0（PB0 下降沿）
- USBPD CC1/CC2 切断：`USBPD_CC_DISABLE_BIT`
- STOP 模式：`PWR_Regulator_LowPower` + `WFI`

## 硬件依赖
PWR 外设、USBPD、EXTI0、GPIOA/B/C/D。
