/**
 * @file pwr.c
 * @brief 电源管理模块实现文件（休眠/唤醒控制）
 * @details 实现系统 STOP 模式休眠控制、EXTI 按键唤醒中断配置、
 *          唤醒后系统恢复以及 GPIO 低功耗模式设置。
 * @author Maiooo
 * @version 1.1
 * @date 2026-05-14
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#include "pwr.h"

/** @brief 休眠唤醒标志位，由 EXTI 中断置位，主循环中消费后清零 */
bool SleepWakeFlag;

/** @brief 休眠计时器开关标志，控制 TIM2 中断中 SleepTimerCnt 的递增使能 */
FunctionalState SleepTimerSwitchFlag;

/** @brief 休眠计数值，每 10ms 递增一次，达到 SLEEP_TIMER 阈值时触发休眠 */
uint32_t SleepTimerCnt;

/**
 * @brief EXTI0 中断服务函数
 * @details 处理按键唤醒事件：
 *          1. 检测 EXTI0 中断标志
 *          2. 重新初始化系统时钟
 *          3. 更新系统核心时钟频率
 *          4. 清除中断挂起标志
 *          5. 设置唤醒标志供主循环处理
 * @note 使用 WCH-Interrupt-fast 快速中断属性以降低中断延迟
 */
void EXTI0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY_EXTI_LINE) != RESET)
    {
        SystemInit();
        SystemCoreClockUpdate();
        SleepWakeFlag = true;
        EXTI_ClearITPendingBit(KEY_EXTI_LINE); 
    }
}

/**
 * @brief EXTI0 中断初始化（按键唤醒）
 * @details 配置唤醒按键引脚为上拉输入模式，下降沿触发外部中断，
 *          并设置 NVIC 抢占优先级和子优先级。
 * @note 此函数在进入 STOP 模式前调用，确保按键可唤醒系统
 */
void exti_key_int_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    EXTI_InitTypeDef EXTI_InitStructure = {0};
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | KEY_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = KEY_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_GPIO_GROUP, &GPIO_InitStructure);

    GPIO_EXTILineConfig(KEY_PORT_SOURCE, KEY_PIN_SOURCE);
    EXTI_InitStructure.EXTI_Line = KEY_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY_EXTI_LINE_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief EXTI0 中断去初始化
 * @details 将按键引脚恢复为上拉输入模式，移除 EXTI 中断配置，
 *          并通过串口打印唤醒信息。
 * @note 在 system_sleep_wake_callback 中调用，用于唤醒后的清理
 */
void exti_key_int_deinit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | KEY_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = KEY_GPIO_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_GPIO_GROUP, &GPIO_InitStructure);

    printf("KEY0 Wake_up\r\n");
}

/**
 * @brief 进入 STOP 休眠模式
 * @details 根据系统状态机当前状态控制休眠流程：
 *          - STATE_IDLE: 使能休眠计数器开始计时
 *          - 其他状态: 禁止休眠计数，清零计数值
 *          当 SleepTimerCnt 达到 SLEEP_TIMER 阈值时：
 *          1. 关闭 ADC 检测引脚
 *          2. 初始化按键唤醒和充电唤醒中断
 *          3. 清零休眠计数器并禁止计数
 *          4. 进入 STOP_Mode_4（低功耗稳压器模式）
 * @note 需在主循环中周期性调用
 */
void system_enter_stop_mode(void)
{
    uint8_t state = fsm_get_state(&my_fsm);

    if (state == STATE_IDLE)
    {
        SleepTimerSwitchFlag = ENABLE;
    }
    else
    {
        SleepTimerSwitchFlag = DISABLE;
        SleepTimerCnt = 0;
    }

    if (SleepTimerCnt >= SLEEP_TIMER)
    {
        printf("进入休眠模式！\n");

        for (uint8_t i = 0; i < LED_COUNT; i++)
        {
            MultiLed_Off((LedId)i);
        }

        ADC_Set_EnablePin(DISABLE);

        set_all_gpio_ipd();

        RCC_HBPeriphClockCmd(RCC_HBPeriph_USBPD, ENABLE);
        USBPD->PORT_CC1 &= ~(0x01<<1);
        USBPD->PORT_CC2 &= ~(0x01<<1);
        RCC_PB1PeriphClockCmd(RCC_PB1Periph_PWR, ENABLE);

        exti_key_int_init();
        EXTI_CHARG_INT_Init();

        SleepTimerCnt = 0;
        SleepTimerSwitchFlag = DISABLE;

        PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);
        
    }
}

/**
 * @brief 休眠唤醒回调函数
 * @details 处理唤醒后的系统恢复操作，按顺序执行：
 *          1. 清除唤醒标志位
 *          2. 关闭按键 EXTI 中断
 *          3. 重新初始化充电检测 GPIO
 *          4. 关闭所有 EXTI 中断
 *          5. 重新初始化 ADC 外设
 *          6. 读取当前电池电压并打印
 * @note 需在主循环中高频调用，确保唤醒标志及时得到处理
 */
void system_sleep_wake_callback(void)
{
    if (SleepWakeFlag)
    {
        SleepWakeFlag = false;

        EXTI_DeInit();

        TIM2_INT_Init(100,9600);

        exti_key_int_deinit();

        CHARG_GPIO_Init();
        
        Delay_Init();
        
        USART_Printf_Init(115200);

        /* 唤醒后立马重新初始化ADC */
        ADC_Init_Peripheral();

        ADC_Set_EnablePin(ENABLE);

        uint16_t Sys_BatVol = ADC_Get_Voltage();
        printf("唤醒电压 -> %d\n", Sys_BatVol);

        /* 初始化LED (用于低电量指示) */
        MultiLed_Init();

        /* 初始化WS2812硬件 (仅配置控制信号，不启动特效) */
        WS2812_Effects_Init();
    }
}

/**
 * @brief 将所有 GPIO 设置为下拉输入模式
 * @details 休眠前将所有未使用的 GPIO 引脚配置为下拉输入以降低功耗：
 *          1. 使能 GPIOA/B/C/D 和 AFIO 时钟
 *          2. 禁用 SWJ 调试接口
 *          3. 将所有 GPIO 引脚设为 IPD 模式
 *          4. 关闭 GPIO 时钟以节省功耗
 * @warning 禁用 SWJ 后调试器将断开，需硬件复位恢复
 */
void set_all_gpio_ipd(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(
        RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOB |
        RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD | RCC_PB2Periph_AFIO,
        ENABLE
    );
    //GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_All;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOB |
                       RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD |
                       RCC_PB2Periph_AFIO | RCC_PB2Periph_USART1, DISABLE);

    RCC_PB1PeriphClockCmd(RCC_PB1Periph_TIM2, DISABLE);
}
