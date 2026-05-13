/**
 * @file pwr.c
 * @brief 电源管理模块实现（休眠/唤醒控制）
 * @author Maiooo
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#include "pwr.h"

bool SLEEP_WAKE_FLAG;           // 休眠唤醒标志位
FunctionalState SLEEP_TIMER_SWITCH_FLAG;   // 休眠计时器开关标志
uint32_t SLEEP_TIMER_CNT;       // 休眠计数值

/**
 * @brief EXTI0中断服务函数
 * @note 处理按键唤醒事件，恢复系统时钟并设置唤醒标志
 */
void EXTI0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI0_IRQHandler(void)
{
    if(EXTI_GetITStatus(KEY_EXTI_LINE)!=RESET)
    {
        SystemInit();
        SystemCoreClockUpdate();                // 更新系统时钟
        EXTI_ClearITPendingBit(KEY_EXTI_LINE);     /* Clear Flag */
        SLEEP_WAKE_FLAG = true;
    }
}

/**
 * @brief EXTI0中断初始化（按键唤醒）
 * @note 配置按键引脚为上拉输入，配置外部中断为下降沿触发
 */
void EXTI_KEY_INT_Init(void)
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
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief EXTI0中断去初始化
 * @note 恢复按键引脚为上拉输入模式，关闭外部中断
 */
void EXTI_KEY_INT_DeInit(void)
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
 * @brief 进入STOP休眠模式
 * @note 根据系统状态控制休眠计时器，达到设定时间后进入低功耗模式
 */
void SYSTEM_Enter_Stop_Mode(void)
{
    /* 获取系统当前状态 */
    uint8_t state = fsm_get_state(&my_fsm);

    if(state == STATE_IDLE)
    {
        /* 开启休眠计数器 */
        SLEEP_TIMER_SWITCH_FLAG = ENABLE;
    }
    else
    {
        SLEEP_TIMER_SWITCH_FLAG = DISABLE;
        SLEEP_TIMER_CNT = 0;
    }

    /* 超时进入休眠状态 */
    if(SLEEP_TIMER_CNT >= SLEEP_TIMER)
    {
        printf("进入休眠模式！\n");

        /* 关闭ADC功能 */
        ADC_Set_EnablePin(DISABLE);

        /* 初始化GPIO EXTI 中断唤醒 */
        EXTI_KEY_INT_Init();
        EXTI_CHARG_INT_Init();

        /* 清零休眠计数值 */
        SLEEP_TIMER_CNT = 0;  

        /* 关闭休眠计数器标志位 */          
        SLEEP_TIMER_SWITCH_FLAG = DISABLE;  

        /* 进入 STOP_Mode_4 */
        PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);
    }
}

/**
 * @brief 休眠唤醒回调函数
 * @note 处理唤醒后的系统恢复操作，包括ADC重新初始化和电压检测
 */
void SYSTEM_Sleep_Wake_Callback(void)
{
    if(SLEEP_WAKE_FLAG)
    {
        /* 清除唤醒标志位 */
        SLEEP_WAKE_FLAG = false;

        /* 失能KEY EXTI中断 */
        EXTI_KEY_INT_DeInit();
        
        /* 重新初始化 CHARG_GPIO */
        CHARG_GPIO_Init();

        /* 关闭所有EXTI中断 */
        EXTI_DeInit();

        /* 唤醒后立马重新初始化ADC */
        ADC_Init_Peripheral();

        // g_adc_dma_transfer_complete = 0;

        System_BatVoltage = ADC_Get_Voltage();
        printf("唤醒电压 -> %d\n",System_BatVoltage);

        // /* 检测电压 */
        // ADC_Start_DMA();

        // /* 等待ADC采样完成 */
        // while (ADC_Is_DMA_Complete() != 1);

        // /* 转换成物理电压值 */
        // ADC_Convert_ToMillivolt(ADC_Get_Average(),3300);
        
        // System_BatVoltage = ADC_Convert_ToMillivolt(ADC_Get_Average(),3300);

        /* 判断当前电压状态 */
        // if(System_BatVoltage < ADC_SHUTDOWN_VOLTAGE)
        // {
        //     /* 禁止所有中断 */
        //     __disable_irq();

        //     //电量过低闪烁5次后进入休眠模式
        //     for(uint32_t i = 0; i < 5; i++)
        //     {
        //         MultiLed_On(LED_ID_1);
        //         Delay_Ms(200);
        //         MultiLed_Off(LED_ID_1);
        //         Delay_Ms(200);
        //     }

        //     /* 打开所有中断 */
        //     __enable_irq();

        //     printf("系统电压 -> %d\n",System_BatVoltage);
        //     printf("电池电压低,自动进入休眠模式。\n");
        //     EXTI_KEY_INT_Init();
        //     SLEEP_TIMER_CNT = SLEEP_TIMER;
        // }
    }
}

void SET_All_GPIO_IPD(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

	/* To reduce power consumption, unused GPIOs need to be set as pull-down inputs */
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA|RCC_PB2Periph_GPIOB|
                          RCC_PB2Periph_GPIOC|RCC_PB2Periph_GPIOD|RCC_PB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_All;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA|RCC_PB2Periph_GPIOB|
                          RCC_PB2Periph_GPIOC|RCC_PB2Periph_GPIOD|RCC_PB2Periph_AFIO, DISABLE);
}


/**
 * @brief 系统当前电量
 */
void Display_Current_Power(uint16_t Value)
{
    if(Value < 3300)
    {
        MultiLed_BlinkTimes(LED_ID_1,300,5);
        SLEEP_TIMER_CNT = SLEEP_TIMER;
    }
    else if ((Value > 3300) && (Value < 3500)) 
    {
        MultiLed_OnFor(LED_ID_1,5000);
    }
    else if ((Value > 3500) && (Value < 3800)) 
    {
        MultiLed_OnFor(LED_ID_1,5000);
        MultiLed_OnFor(LED_ID_2,5000);          
    }
    else if ((Value > 3800) && (Value < 4000)) 
    {
        MultiLed_OnFor(LED_ID_1,5000);
        MultiLed_OnFor(LED_ID_2,5000);
        MultiLed_OnFor(LED_ID_3,5000);
    } 
    else if (Value > 4000) 
    {
        MultiLed_OnFor(LED_ID_1,5000);
        MultiLed_OnFor(LED_ID_2,5000);
        MultiLed_OnFor(LED_ID_3,5000);
        MultiLed_OnFor(LED_ID_4,5000);            
    }  
}

/**
 * @brief 充电模式下显示电池当前电量
 */
void Display_Charging_Battery_Voltage(uint16_t Value)
{
    if(Value < 3300)
    {
        MultiLed_On(LED_ID_1);
    }
    else if ((Value > 3300) && (Value < 3500)) 
    {
        MultiLed_On(LED_ID_1);
    }
    else if ((Value > 3500) && (Value < 3800)) 
    {
        MultiLed_On(LED_ID_1);
        MultiLed_On(LED_ID_2);
      
    }
    else if ((Value > 3800) && (Value < 4000)) 
    {
        MultiLed_On(LED_ID_1);
        MultiLed_On(LED_ID_2);
        MultiLed_On(LED_ID_3);

    } 
    else if (Value > 4000) 
    {
        MultiLed_On(LED_ID_1);
        MultiLed_On(LED_ID_2);
        MultiLed_On(LED_ID_3);
        MultiLed_On(LED_ID_4);
    } 
}