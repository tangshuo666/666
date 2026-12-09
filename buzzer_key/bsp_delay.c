#include "bsp_delay.h"

/* 纯软件空循环延时，不使用 SysTick、不使用任何硬件定时器。
 * 72MHz 主频下校准：
 *   - Delay_us：内层 volatile 循环，约 9 次 ≈ 1us
 *   - Delay_ms：由 us 延时累加
 * volatile 防止编译器把空循环优化掉。
 */
void Delay_Init(void)
{
    /* 纯软件延时无需初始化，保留接口以兼容原调用 */
}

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
