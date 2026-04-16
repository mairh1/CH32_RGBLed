#include "main.h"

// ================= 全局状态机实例 =================
fsm_t my_fsm;

// ================= 全局变量 =================
uint16_t System_BatVoltage;
uint8_t WS2812_style = 0;

// ================= WS2812 HSV颜色 =================
HSVColor_t RED_Color = {HSV_H_RED,255,64};
HSVColor_t CYAN_Color = {HSV_H_CYAN,255,10};

// ================= 状态处理函数表 =================
// 注意：表的大小必须等于 STATE_COUNT
static const fsm_state_handler_t my_state_table[STATE_COUNT] = {
    [STATE_IDLE]   = state_idle_handler,
    [STATE_ACTIVE] = state_active_handler,
    [STATE_CHARG]  = state_charg_handler,
    [STATE_ERROR]  = state_error_handler
};

// ================= 函数声明 =================
void Choose_EffectMode(uint8_t Count);

// 无特效
EffectParams_t nove = {
    .type = EFFECT_NONE,
    .color = {.hue = 0, .saturation = 0, .value = 0},  
    .intensity = 0
};

// 红色静态
EffectParams_t static_style = {
    .type = EFFECT_STATIC,
    .color = {.hue = 0, .saturation = 255, .value = 128},  // 红色
    .intensity = 128
};

// 呼吸灯效果
EffectParams_t breathing = {
    .type = EFFECT_BREATHING,
    .color = {.hue = 0, .saturation = 255, .value = 128},  // 红色
    .speed = 10,  // 10ms/步
    .steps = 100,
    .intensity = 200
};

// 追逐效果
EffectParams_t chase = {
    .type = EFFECT_CHASE,
    .color = {.hue = 0, .saturation = 255, .value = 128},  // 红色
    .speed = 10,  // 50ms/步
    .steps = 0,
    .intensity = 150
};

// 随机闪烁效果
EffectParams_t random = {
    .type = EFFECT_RANDOM_BLINK,
    .color = {.hue = 0, .saturation = 255, .value = 128},  // 红色
    .speed = 100,  // 50ms/步
    .steps = 0,
    .intensity = 150
};

// 启动波浪特效
EffectParams_t wave_params = {
    .type = EFFECT_WAVE,
    .color = {.hue = 0, .saturation = 255, .value = 128},  // 红色
};

// 波浪式点亮
EffectParams_t wave_fadein = {
    .type = EFFECT_WAVE_FADEIN,
    .color = {.hue = 0, .saturation = 255, .value = 128},  // 红色
};


int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();

    /* 设置所有led灯为下拉输入 */
    SET_All_GPIO_IPD();

    Delay_Init();
    USART_Printf_Init(115200);
    printf("SystemClk:%d\r\n", SystemCoreClock);
    printf("开机自检中。。。\n");

    // 初始化状态机
    fsm_status_t status = fsm_init(&my_fsm, STATE_IDLE, my_state_table, NULL); 
    
    if (status != FSM_OK) 
        while (1);//系统初始化失败

    /* TIM2 10ms 定时器初始化 */
    TIM2_INT_Init(100,9600); 

    /* 初始化按键 */
    Key_Init();

    /* 初始化充电连接引脚 */
    CHARG_GPIO_Init();

    /* 初始化WS2812驱动 */
    WS2812_Effects_Init();

    /* 初始化ADC */
    ADC_Peripheral_Init();

    /* 初始化LED */
    LED_Init();

    /* 检查电池电压 (自检三遍防止电压不准) */
    System_BatVoltage = ADC_DMA_Get_Value();
    printf("电池当前电压1 -> %d\n",System_BatVoltage);

    System_BatVoltage = ADC_DMA_Get_Value();
    printf("电池当前电压2 -> %d\n",System_BatVoltage);

    System_BatVoltage = ADC_DMA_Get_Value();
    printf("电池当前电压3 -> %d\n",System_BatVoltage);

    if(System_BatVoltage < ADC_SHUTDOWN_VOLTAGE)
    {
        // 电量过低闪烁5次后进入休眠模式
        for(uint32_t i = 0; i < 5; i++)
        {
            MultiLed_On(LED_ID_1);
            Delay_Ms(200);
            MultiLed_Off(LED_ID_1);
            Delay_Ms(200);
        }
        printf("电池电压低,自动进入休眠模式。\n");
        EXTI_KEY_INT_Init();
        SLEEP_TIMER_CNT = SLEEP_TIMER;
    }
    else
    {
        printf("电池电压 --> %dmV\n",System_BatVoltage);
        printf("自检结束！\n");
    }

    WS2812_Effects_Start(nove);

    while(1)
    {
        /* 休眠定时超时进入停止模式 */
        SYSTEM_Enter_Stop_Mode();

        /* 休眠唤醒回调函数 */
        SYSTEM_Sleep_Wake_Callback();

        /* LED状态机处理函数 */
        MultiLed_Process();

        /* 充电插入检测 */
        CHARG_Check_State();

        /* 非阻塞更新WS2812特效 */
        WS2812_Effects_Update();
    }
}

void state_idle_handler(fsm_t * fsm, uint8_t event) 
{
    /* 清零休眠计时器 */
    SLEEP_TIMER_CNT = 0;             

    switch (event) 
    {
        case EVENT_SINGLE_CLICK: // 
        {
            printf("[IDLE] Button : Single Click\n");

            /* 检测系统电池电压 */
            GPIO_ResetBits(GPIOA,GPIO_Pin_10);
            Delay_Ms(100);

            System_BatVoltage = ADC_DMA_Get_Value();

            printf("t_BAT_VAL = %d\n",System_BatVoltage);
            GPIO_SetBits(GPIOA,GPIO_Pin_10);
            /* 显示当前电量对应的LED灯 */
            Display_Current_Power(System_BatVoltage);

            break;
        }

        case EVENT_DOUBLE_CLICK:
            printf("[IDLE] Button : Double Click\n");
            break;

        case EVENT_LONG_CLICK:
            /* 打开WS2812电源 */
            GPIO_SetBits(GPIOA,GPIO_Pin_6); 
            Delay_Ms(50);

            printf("DCDC 5V Power--ON \n");

            /* 切换至工作状态 */
            fsm_set_state(fsm,STATE_ACTIVE);

            /* 更新WS2812显示 */
            switch_WS2812_Style(WS2812_style);
            break;

        default:
            printf("[IDLE] Ignore the event: %d\n", event);
            break;
    }
}

void state_active_handler(fsm_t * fsm, uint8_t event) 
{
    /* 清零休眠计时器 */
    SLEEP_TIMER_CNT = 0;            

    switch (event) 
    {
        case EVENT_SINGLE_CLICK:
            printf("[ACTIVE] Button : Single Click\n");
            break;

        case EVENT_DOUBLE_CLICK:
            printf("[ACTIVE] Button : Double Click\n");

            if(WS2812_style >= 5)
                WS2812_style = 0;
            else 
                WS2812_style++;

            switch_WS2812_Style(WS2812_style);
            break;

        case EVENT_LONG_CLICK:
            printf("DCDC 5V Power--OFF \n");

            /* 关闭ws2812显示 */
            WS2812_Effects_Stop();

            /* 关闭WS2812电源 */
            GPIO_ResetBits(GPIOA,GPIO_Pin_6); 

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
            SLEEP_TIMER_SWITCH_FLAG = DISABLE;
            SLEEP_TIMER_CNT = 0;
            
            /* 充电模式下禁止使用ws2812 */
            WS2812_POWER_OFF();
            
            /* 开启ADC 1s 间隔采样标记 */
            CHARG.Tick_Flag = SET;

            printf("charg EVENT START!\n");
            break;

        case EVENT_STOP:
            /* 重新启动休眠计数器 */
            SLEEP_TIMER_SWITCH_FLAG = ENABLE;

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


void switch_WS2812_Style(uint8_t style)
{
    switch (style) 
    {
        case 0:
            WS2812_Effects_Start(static_style);
            break;

        case 1:
            WS2812_Effects_Start(breathing);
            break;

        case 2:
            WS2812_Effects_Start(chase);
            break;

        case 3:
            WS2812_Effects_Start(random);
            break;

        case 4:
            WS2812_Effects_Start(wave_params);
            break;

        case 5:
            WS2812_Effects_Start(wave_fadein); 
            break;

        default:    
            break;
    }
}