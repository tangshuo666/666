#include "bsp_key.h"
#include "bsp_delay.h"

/* 中断里置位、主循环取走的“按一下”事件标志 */
static volatile uint8_t s_key_event[2] = {0, 0};

#define KEY_DEBOUNCE_MS  20    /* 软件消抖时间 */

/* K1(PA0) -> EXTI0 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);

        /* 关闭本中断线，防止抖动期间重复进入 */
        EXTI->IMR &= (uint32_t)~KEY1_EXTI_LINE;
        Delay_ms(KEY_DEBOUNCE_MS);          /* 纯软件延时，不使用定时器 */

        /* 抖动结束后仍为高电平，才算一次有效按下 */
        if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == SET)
            s_key_event[KEY1] = 1;

        /* 清掉消抖期间累积的挂起位，再重新使能 */
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
        EXTI->IMR |= KEY1_EXTI_LINE;
    }
}

/* K2(PC13) -> EXTI13，与 EXTI10~15 共用本向量 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);

        EXTI->IMR &= (uint32_t)~KEY2_EXTI_LINE;
        Delay_ms(KEY_DEBOUNCE_MS);

        if (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == SET)
            s_key_event[KEY2] = 1;

        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
        EXTI->IMR |= KEY2_EXTI_LINE;
    }
}

/* 按键 GPIO + 外部中断初始化
 * 指南者 K1(PA0)/K2(PC13) 外部电路已下拉，按下接 3.3V 为高电平，
 * 故采用上升沿触发。AFIO 时钟必须打开才能把 GPIO 映射到 EXTI 线。
 */
void KEY_EXTI_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_CLK | KEY2_CLK | RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    /* PA0 -> EXTI0 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* PC13 -> EXTI13 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);
    EXTI_InitStructure.EXTI_Line    = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel = KEY1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY2_IRQn;   /* EXTI15_10_IRQn */
    NVIC_Init(&NVIC_InitStructure);
}

/* 主循环取走一次按键事件（读后清零，保证一次按下只触发一次）*/
uint8_t KEY_TakeEvent(uint8_t key)
{
    if (key == KEY1 || key == KEY2)
    {
        if (s_key_event[key])
        {
            s_key_event[key] = 0;
            return 1;
        }
    }
    return 0;
}
