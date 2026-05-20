/**
 * @file    main.c
 * @brief   主模块实现文件 — 系统入口与顶层业务逻辑
 * @details 实现系统初始化流程、主循环调度以及 FSM 各状态处理函数。
 *          系统架构采用超级循环（Super Loop）配合有限状态机（FSM）的协作式调度：
 *          - 定时器中断（TIM2, 10ms）驱动按键检测、充电检测 Tick 计数和休眠计时
 *          - FSM 管理系统四种状态（IDLE / ACTIVE / CHARG / ERROR）间的切换
 *          - 各业务模块（LED、ADC、WS2812 特效等）均在主循环中非阻塞轮询
 *
 * @author  Maiooo
 * @version 2.0
 * @date    2026-05-19
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#include "main.h"
#include "ws2812_effects_config.h"

/*============================================================================*/
/*                          配置宏定义                                          */
/*============================================================================*/

/**
 * @brief 上电低压检测重复采样次数
 * @note  多次采样确保等待 ADC 分压电路稳定后的数值可靠
 */
#define LOW_BATTERY_SAMPLE_CNT  3

/*============================================================================*/
/*                          全局变量定义                                        */
/*============================================================================*/

/**
 * @brief 系统主状态机实例
 * @details 在 main 函数中通过 fsm_init() 初始化为 STATE_IDLE，
 *          绑定 my_state_table 状态处理函数表。
 */
fsm_t my_fsm;

/**
 * @brief 系统电池电压（mV）
 * @details 上电自检时初始化，运行期间由 ADC 模块更新。
 *          各业务模块（电量显示、低压保护）通过读取此变量获取当前电压。
 */
uint16_t System_BatVoltage;

/*============================================================================*/
/*                          FSM 状态处理函数表                                  */
/*============================================================================*/

/**
 * @brief FSM 状态处理函数表
 * @details 按 STATE_xxx 枚举索引映射到对应的处理函数。
 * @note  数组大小必须等于 STATE_COUNT，否则 fsm_init 会返回错误
 */
static const fsm_state_handler_t my_state_table[STATE_COUNT] = {
    [STATE_IDLE]   = state_idle_handler,
    [STATE_ACTIVE] = state_active_handler,
    [STATE_CHARG]  = state_charg_handler,
    [STATE_ERROR]  = state_error_handler
};

/*============================================================================*/
/*                          静态函数声明                                        */
/*============================================================================*/

/**
 * @brief  检查电池电压，低压时进入休眠模式
 * @retval 1  电池电压低于阈值，已触发休眠
 * @retval 0  电池电压正常
 */
static uint8_t check_low_battery_and_sleep(void);

/*============================================================================*/
/*                          主函数 — 系统入口                                  */
/*============================================================================*/

/**
 * @brief  系统主函数
 * @details 执行顺序：
 *          1. 系统级初始化（时钟、延时、串口）
 *          2. FSM 状态机初始化
 *          3. 各外设模块初始化（TIM、按键、充电检测、ADC、LED、WS2812）
 *          4. 电池电压检测与低压判断
 *          5. 进入超级循环（Super Loop）：
 *             a. 休眠唤醒后恢复处理
 *             b. 休眠超时判断与 STOP 模式进入
 *             c. LED 状态机轮询
 *             d. 充电插拔检测
 *             e. WS2812 特效非阻塞更新
 * @return int 本函数不应返回
 */
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();

    Delay_Init();
    USART_Printf_Init(115200);
    printf("SystemClk:%d\r\n", SystemCoreClock);
    printf("开机自检中。。。\n");

    fsm_status_t status = fsm_init(&my_fsm, STATE_IDLE, my_state_table, NULL);

    if (status != FSM_OK)
    {
        printf("FSM init failed: %d\n", status);
        while (1);
    }

    /* TIM2 10ms 定时器初始化 */
    TIM2_INT_Init(100,9600);

    /* 初始化按键 */
    Key_Init();

    /* 初始化充电连接引脚 */
    CHARG_GPIO_Init();

    /* 初始化ADC (先于电池检测) */
    ADC_Init_Peripheral();

    /* 初始化LED (用于低电量指示) */
    MultiLed_Init();

    /* 初始化WS2812硬件 (仅配置控制信号，不启动特效) */
    WS2812_Effects_Init();

    /* 检查电池电压：多次采样取最后的值，等待分压电路稳定 */
    for (uint8_t i = 0; i < LOW_BATTERY_SAMPLE_CNT; i++)
    {
        System_BatVoltage = ADC_Get_Voltage();
    }

    printf("电池电压 --> %dmV\n", System_BatVoltage);

    if (System_BatVoltage < ADC_SHUTDOWN_VOLTAGE)
    {
        for (uint32_t i = 0; i < 5; i++)
        {
            MultiLed_On(LED_ID_1);
            Delay_Ms(200);
            MultiLed_Off(LED_ID_1);
            Delay_Ms(200);
        }
        printf("电池电压低,自动进入休眠模式。\n");
        SleepTimerCnt = SLEEP_TIMER;
        SleepTimerSwitchFlag = ENABLE;
    }
    else
    {
        printf("自检结束！\n");
    }

    while(1)
    {
        /* 休眠唤醒回调函数 */
        system_sleep_wake_callback();

        /* 休眠定时超时进入停止模式 */
        system_enter_stop_mode();

        /* LED状态机处理函数 */
        MultiLed_Process();

        /* 充电插入检测 */
        CHARG_Check_State();

        /* 非阻塞更新WS2812特效 */
        WS2812_Effects_Update();
    }
}

/*============================================================================*/
/*                          静态辅助函数                                        */
/*============================================================================*/

static uint8_t check_low_battery_and_sleep(void)
{
    System_BatVoltage = ADC_Get_Voltage();
    printf("bat_voltage -> %d\n", System_BatVoltage);

    if (System_BatVoltage < ADC_SHUTDOWN_VOLTAGE)
    {
        printf("电池电压低,自动进入休眠模式。\n");
        SleepTimerCnt = SLEEP_TIMER;
        SleepTimerSwitchFlag = ENABLE;
        return 1;
    }
    return 0;
}

/*============================================================================*/
/*                      FSM 状态处理函数实现                                    */
/*============================================================================*/

void state_idle_handler(fsm_t * fsm, uint8_t event) 
{
    /* 清零休眠计时器 */
    SleepTimerCnt = 0;             

    switch (event) 
    {
        case EVENT_SINGLE_CLICK:
        {
            printf("[IDLE] Button : Single Click\n");

            uint16_t voltage = ADC_Get_Voltage();
            printf("bat_voltage -> %d\n", voltage);

            display_current_power(voltage);
            break;
        }

        case EVENT_DOUBLE_CLICK:
        {
            printf("[IDLE] Button : Double Click\n");

            if (check_low_battery_and_sleep())
            {
                break;
            }
            break;
        }
 
        case EVENT_LONG_CLICK:
        {
            if (check_low_battery_and_sleep())
            {
                break;
            }

            /* 打开WS2812电源 */
            ws2812_power_on_sequence();

            /* 切换至工作状态 */
            fsm_set_state(fsm,STATE_ACTIVE);

            switch_WS2812_Style(WS2812_style);
            break;
        }

        default:
            printf("[IDLE] Ignore the event: %d\n", event);
            break;
    }
}

void state_active_handler(fsm_t * fsm, uint8_t event) 
{
    /* 清零休眠计时器 */
    SleepTimerCnt = 0;            

    switch (event) 
    {
        case EVENT_SINGLE_CLICK:
            printf("[ACTIVE] Button : Single Click\n");
            break;

        case EVENT_DOUBLE_CLICK:
            printf("[ACTIVE] Button : Double Click\n");

            if(WS2812_style >= WS2812_STYLE_MAX - 1)
                WS2812_style = 0;
            else 
                WS2812_style++;

            switch_WS2812_Style(WS2812_style);
            break;

        case EVENT_LONG_CLICK:
            /* 关闭ws2812显示和电源 */
            ws2812_power_off_sequence();

            /* 切换至休眠状态 */
            fsm_set_state(fsm,STATE_IDLE);
            break;

        default:
            printf("[ACTIVE] Ignore the event: %d\n", event);
            break;
    }
}

void state_charg_handler(fsm_t * fsm, uint8_t event)
{
    switch (event) 
    {
        case EVENT_START:
            /* 充电状态下关闭休眠计数器，并清理休眠计数值 */
            SleepTimerSwitchFlag = DISABLE;
            SleepTimerCnt = 0;
            
            /* 充电模式下禁止使用ws2812 */
            WS2812_PowerOff();
            
            /* 开启ADC 1s 间隔采样标记 */
            CHARG.Tick_Flag = SET;

            printf("charg EVENT START!\n");
            break;

        case EVENT_STOP:
            /* 重新启动休眠计数器 */
            SleepTimerSwitchFlag = ENABLE;

            /* 关闭ADC 1s 间隔采样标记*/
            CHARG.Tick_Flag = RESET;

            /* 清零计数值 */
            CHARG.Tick_Cnt = 0;

            /* 关闭所有LED灯 */
            MultiLed_Off(LED_ID_1);
            MultiLed_Off(LED_ID_2);
            MultiLed_Off(LED_ID_3);
            MultiLed_Off(LED_ID_4);   

            printf("charg EVENT STOP!\n");
            break;

        default:
            printf("[CHARG] Ignored event: %d \n", event);
            break;
    }
}

void state_error_handler(fsm_t * fsm, uint8_t event) 
{
    switch (event) 
    {
        // case EVENT_STOP:
        //     printf("[ERROR] Handle the STOP event, clear the error, and return IDLE\n");
        //     fsm_set_state(fsm, STATE_IDLE);
        //     break;
        default:
            printf("[ERROR] Ignored event: %d (please send the STOP command first)\n", event);
            break;
    }
}
