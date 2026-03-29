 /**
 * @file key.c
 * @brief 按键驱动模块实现文件
 * @author Maiooo
 * @version 1.0
 * @date 2026-03-09
 *
 * This file is licensed under the terms of the WTFPL (Do What The Fuck You Want To Public License).
 * You should have received a copy of the WTFPL license along with this software.
 * If not, see <http://www.wtfpl.net/>.
 */

#include "key.h"

static Button btn1; // 定义一个按键对象实例

// 声明外部全局状态机实例（在外部定义，此处声明以便使用）
extern fsm_t my_fsm;

/**
 * @brief 初始化按键GPIO
 * @param None
 * @return None
 * @note 配置按键引脚为上拉输入模式，50MHz速度
 */
static void KEY_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能GPIO端口时钟
    RCC_PB2PeriphClockCmd(KEY_PeripheralClock, ENABLE);

    // 配置GPIO参数
    GPIO_InitStructure.GPIO_Pin = KEY_Pin;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; // 上拉输入

    // 初始化GPIO
    GPIO_Init(KEY_Group, &GPIO_InitStructure);
}

/**
 * @brief 读取指定按键的GPIO状态
 * @param button_id 按键ID，目前仅支持Key_1
 * @return uint8_t 按键状态：0表示释放，1表示按下
 * @note 该函数读取GPIO状态并转换为按键逻辑状态
 */
static uint8_t read_key_gpio(uint8_t button_id)
{
    switch (button_id)
    {
        case Key_1:
            // 当GPIO读取为Bit_RESET（低电平）时，表示按键按下，返回0
            // 注意：此处的0/1是按键库的active_low参数需要的值
            return (GPIO_ReadInputDataBit(KEY_Group, KEY_Pin) == Bit_RESET) ? 0 : 1;
        default:
            return 0;
    }
}

/**
 * @brief 按键1单击事件处理回调
 * @param btn 按键对象指针
 * @return None
 * @note 触发时：1.清零休眠计数器 2.向状态机发送单击事件
 */
void btn1_single_click_handler(Button* btn)
{
    /* 清零休眠计数值 */
    SLEEP_TIMER_CNT = 0;

    /* 状态机触发指定事件 */
    fsm_dispatch_event(&my_fsm, EVENT_SINGLE_CLICK);
    printf("ti\n");
}

/**
 * @brief 按键1双击事件处理回调
 * @param btn 按键对象指针
 * @return None
 * @note 触发时：1.清零休眠计数器 2.向状态机发送双击事件
 */
void btn1_double_click_handler(Button* btn)
{
    /* 清零休眠计数值 */
    SLEEP_TIMER_CNT = 0;

    /* 状态机触发指定事件 */
    if(fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_DOUBLE_CLICK);
    }
    
}

/**
 * @brief 按键1长按开始事件处理回调
 * @param btn 按键对象指针
 * @return None
 * @note 触发时：1.清零休眠计数器 2.向状态机发送长按事件
 */
void btn1_long_press_start_handler(Button* btn)
{
    /* 清零休眠计数值 */
    SLEEP_TIMER_CNT = 0;

    /* 状态机触发指定事件 */
    if(fsm_get_state(&my_fsm) != STATE_CHARG)
    {
        fsm_dispatch_event(&my_fsm, EVENT_LONG_CLICK);
    }
    
}

/**
 * @brief 按键模块初始化函数
 * @param None
 * @return None
 * @note 1.初始化GPIO 2.初始化按键对象 3.注册事件回调 4.启动按键检测
 */
void Key_Init(void)
{
    // 初始化按键GPIO
    KEY_GPIO_Init();

    // 初始化按键对象
    // 参数：按键对象、GPIO读取函数、active_low（低电平有效）、按键ID
    button_init(&btn1, read_key_gpio, Bit_RESET, Key_1);

    // 注册事件回调函数
    button_attach(&btn1, BTN_SINGLE_CLICK, btn1_single_click_handler);
    button_attach(&btn1, BTN_DOUBLE_CLICK, btn1_double_click_handler);
    button_attach(&btn1, BTN_LONG_PRESS_START, btn1_long_press_start_handler);

    // 启动按键检测
    button_start(&btn1);
}
