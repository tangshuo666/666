#include "bsp_key.h"
#include "FreeRTOS.h"
#include "task.h"

/* FreeRTOS 版按键：中断极短，只置 pending 标志；
 * 消抖在任务侧 KEY_TakeEvent() 用系统 tick 时间戳完成，不在 ISR 里忙等。 */
static volatile uint8_t s_key_pending[2] = {0, 0};

#define KEY_DEBOUNCE_TICKS  20    /* 20ms @ 1ms tick */

/* K1(PA0) -> EXTI0 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
        /* 确认仍为按下电平（上升沿），置 pending 给任务处理 */
        if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == SET)
            s_key_pending[KEY1] = 1;
    }
}

/* K2(PC13) -> EXTI13，与 EXTI10~15 共用本向量 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
        if (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == SET)
            s_key_pending[KEY2] = 1;
    }
}

/* 按键 GPIO + 外部中断初始化
 * 指南者 K1(PA0)/K2(PC13) 外部电路已下拉，按下接 3.3V 为高电平，上升沿触发。
 * 中断优先级设为 5（>= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY=5），
 * 使用 PriorityGroup_4 全部 4 位作抢占优先级。 */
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

    /* FreeRTOS 要求：使用组4（4位抢占优先级），中断优先级数值 >=5 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    NVIC_InitStructure.NVIC_IRQChannel = KEY1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY2_IRQn;   /* EXTI15_10_IRQn */
    NVIC_Init(&NVIC_InitStructure);
}

/* 任务侧取按键事件（读后清零，一次按下只触发一次）。
 * 消抖：检测到 pending 后等待 KEY_DEBOUNCE_TICKS，再确认电平仍为按下。 */
uint8_t KEY_TakeEvent(uint8_t key)
{
    if (key != KEY1 && key != KEY2) return 0;
    if (!s_key_pending[key]) return 0;

    /* 等到按键稳定；这里在任务上下文，用 vTaskDelay 不阻塞其它任务 */
    vTaskDelay(KEY_DEBOUNCE_TICKS);

    /* 清 pending（先清，抖动产生的重复 pending 会在下一轮处理） */
    s_key_pending[key] = 0;

    /* 稳定后仍按下才算有效（高电平有效） */
    if ((key == KEY1 && GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == SET) ||
        (key == KEY2 && GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == SET))
    {
        /* 等松手，避免长按连续触发 */
        while ((key == KEY1 && GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == SET) ||
               (key == KEY2 && GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == SET))
        {
            vTaskDelay(5);
        }
        return 1;
    }
    return 0;
}
