#include "bsp_delay.h"

/* SysTick 毫秒计数器，中断里自增，主循环读取 */
static volatile uint32_t s_ms_ticks = 0;

/* SysTick 中断服务函数：每 1ms 进入一次 */
void SysTick_Handler(void)
{
    s_ms_ticks++;
}

/* 初始化 SysTick：SystemCoreClock=72MHz，重装值 = 72000-1 => 1ms 中断 */
void Delay_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000);
}

uint32_t SysTick_GetTick(void)
{
    return s_ms_ticks;
}

/* 纯软件空循环延时（不依赖 SysTick），用于蜂鸣器方波等短延时。
 * 72MHz 主频下校准：内层 volatile 循环约 9 次 ≈ 1us。
 * volatile 防止编译器把空循环优化掉。
 */
void Delay_us(uint32_t nus)
{
    volatile uint32_t i;
    while (nus--)
    {
        i = 9;              /* 72MHz 下约 1us */
        while (i--);
    }
}

void Delay_ms(uint32_t nms)
{
    while (nms--)
    {
        Delay_us(1000);
    }
}
