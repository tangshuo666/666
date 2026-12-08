#include "bsp_delay.h"

/* 基于 SysTick 的毫秒延时，不开启中断，纯查询 COUNTFLAG
 * 依赖 system_stm32f10x.c 中 SystemInit() 把 SystemCoreClock 设为 72MHz
 */
static uint32_t fac_ms = 0;   /* 每毫秒的 SysTick 计数值 */

void Delay_Init(void)
{
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);  /* 72MHz / 8 = 9MHz */
    fac_ms = SystemCoreClock / 8000;                       /* 9MHz => 9000 次 = 1ms */
}

void Delay_ms(uint32_t nms)
{
    uint32_t temp;

    SysTick->LOAD = nms * fac_ms;
    SysTick->VAL  = 0x00;
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

    do
    {
        temp = SysTick->CTRL;
    } while ((temp & 0x01) && !(temp & (1 << 16)));  /* 等 COUNTFLAG 置位 */

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    SysTick->VAL  = 0x00;
}

/* 微秒延时（用于无源蜂鸣器方波） */
void Delay_us(uint32_t nus)
{
    uint32_t temp;

    SysTick->LOAD = nus * (SystemCoreClock / 8000000);  /* 9MHz => 每 us 9 次 */
    SysTick->VAL  = 0x00;
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

    do
    {
        temp = SysTick->CTRL;
    } while ((temp & 0x01) && !(temp & (1 << 16)));

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    SysTick->VAL  = 0x00;
}
