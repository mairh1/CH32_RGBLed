/**
 * @file charg.c
 * @brief 电源输入模块实现
 * @author Maiooo
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#include "charg.h"

/* 注册结构体 */
charg_t CHARG = {RESET, RESET, 0};

/**
 * @brief EXTI9_5 中断服务函数
 * @note 处理按键唤醒事件，恢复系统时钟并设置唤醒标志。
 *       此中断用于处理 EXTI Line 7（引脚 7）的下降沿触发。
 */
void EXTI9_5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI9_5_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line7) != RESET)
    {
        SystemInit();
        SystemCoreClockUpdate();                // 更新系统时钟
        EXTI_ClearITPendingBit(EXTI_Line7);     /* Clear Flag */
        SLEEP_WAKE_FLAG = true;
    }
}

/**
 * @brief 初始化 CHARG GPIO
 * @note 配置引脚为上拉输入模式。
 */
void CHARG_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOA 时钟 */
    RCC_PB2PeriphClockCmd(CHARG_CLOCK, ENABLE);

    /* 配置引脚为上拉输入 */
    GPIO_InitStructure.GPIO_Pin = CHARG_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GROUP, &GPIO_InitStructure);
}

/**
 * @brief 初始化 CHARG 外部中断（按键唤醒）
 * @note 配置按键引脚为上拉输入，外部中断为下降沿触发。
 */
void EXTI_CHARG_INT_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    EXTI_InitTypeDef EXTI_InitStructure = {0};
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    /* 使能 AFIO 和 CHARG 时钟 */
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_AFIO | CHARG_CLOCK, ENABLE);

    /* 配置 GPIO */
    GPIO_InitStructure.GPIO_Pin = CHARG_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARG_GROUP, &GPIO_InitStructure);

    /* 配置外部中断 */
    GPIO_EXTILineConfig(CHARG_PortSource, CHARG_PinSource);
    EXTI_InitStructure.EXTI_Line = CHARG_EXTI_Line;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* 配置 NVIC */
    NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief 检查充电状态并处理事件
 * @note 根据充电器插入状态切换系统模式，并触发相应事件。
 */
void CHARG_Check_State(void)
{
    /* 充电器插入状态 */
    if (CHARG.State == SET)
    {
        /* 检测到充电器移除 */
        if (GPIO_ReadInputDataBit(CHARG_GROUP, CHARG_PIN) == SET)
        {
            /* 充电已移除 */
            CHARG.State = RESET;

            /* 先执行完充电停止事件 */
            fsm_dispatch_event(&my_fsm, EVENT_STOP);

            /* 再执行模式切换 */
            fsm_set_state(&my_fsm, STATE_IDLE);

            /* 关闭所有 LED 灯 */
            MultiLed_Off(LED_ID_1);
            MultiLed_Off(LED_ID_2);
            MultiLed_Off(LED_ID_3);
            MultiLed_Off(LED_ID_4);

            /* 清空计数 */
            CHARG.Tick_Cnt = 0;

            /* 避免触发下面的电量显示，直接跳出函数 */
            return;
        }

        /* 达到阈值时触发 ADC 采样 */
        if (CHARG.Tick_Cnt == CHARG_TICK_THRESHOLD)
        {
            /* 清空计数 */
            CHARG.Tick_Cnt = 0;

            /* 触发 ADC 采样 */
            System_BatVoltage = ADC_DMA_Get_Value();
        }

        /* 充电模式下持续显示电量 */
        Display_Charging_Battery_Voltage(System_BatVoltage);
    }
    /* 充电器未插入状态 */
    else
    {
        /* 检测到充电器插入 */
        if (GPIO_ReadInputDataBit(CHARG_GROUP, CHARG_PIN) == RESET)
        {
            /* 切换至充电状态 */
            CHARG.State = SET;

            /* 先执行完状态切换 */
            fsm_set_state(&my_fsm, STATE_CHARG);

            /* 再执行开始充电事件 */
            fsm_dispatch_event(&my_fsm, EVENT_START);
        }
    }
}
