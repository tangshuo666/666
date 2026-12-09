#include "bsp_key.h"
#include "bsp_delay.h"

#define KEY_DEBOUNCE_CNT  20    /* 消抖次数（按主循环调用次数计）*/

/* 按键 GPIO 初始化：浮空输入
 * 指南者 K1(PA0)/K2(PC13) 外部电路已下拉，按下接 3.3V 为高电平
 */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_CLK | KEY2_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);
}

/* 非阻塞读取：按住返回 KEY_ON，否则 KEY_OFF */
uint8_t KEY_Press(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    return (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == SET) ? KEY_ON : KEY_OFF;
}

/* 阻塞式按键扫描：按下后等松手，长按只触发一次 */
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == SET)
    {
        while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == SET);  /* 松手检测 */
        return KEY_ON;
    }
    return KEY_OFF;
}

/* 非阻塞触发式：检测完整的一次"按下-松手"。
 * 状态机不阻塞主循环，所以蜂鸣器方波可以持续输出。
 * 消抖用软件延时，不使用定时器。
 * 用法：每个按键定义一个 KEY_State_t 变量并传入（初值 0 即可）。
 */
uint8_t KEY_Click(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, KEY_State_t* st)
{
    uint8_t pressed = (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == SET);

    if (st->state == 0)             /* 等待按下 */
    {
        if (pressed)
        {
            if (st->cnt < KEY_DEBOUNCE_CNT)
                st->cnt++;
            if (st->cnt >= KEY_DEBOUNCE_CNT)
            {
                st->cnt = 0;
                st->state = 1;      /* 确认按下 -> 等待松手 */
            }
        }
        else
            st->cnt = 0;            /* 未稳定按下，清零重来 */
    }
    else                            /* 等待松手 */
    {
        if (!pressed)
        {
            if (st->cnt < KEY_DEBOUNCE_CNT)
                st->cnt++;
            if (st->cnt >= KEY_DEBOUNCE_CNT)
            {
                st->cnt = 0;
                st->state = 0;      /* 确认松手 -> 回到等待按下 */
                return KEY_ON;      /* 一次完整点击 */
            }
        }
        else
            st->cnt = 0;
    }
    return KEY_OFF;
}
