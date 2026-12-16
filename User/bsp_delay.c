#include "bsp_delay.h"

/* 引入 FreeRTOS 后 SysTick 由内核管理，本文件不再定义 SysTick_Handler，
 * 也不再调用 SysTick_Config()。毫秒级延时统一用 FreeRTOS 的 vTaskDelay。 */

/* DWT (Data Watchpoint and Trace) 周期计数器：Cortex-M3 自带，
 * 与 SysTick 完全独立，72MHz 下每周期 1/72MHz ≈ 13.9ns，适合单总线精确延时。
 * 本工程老版 CMSIS 无 DWT 结构体定义，直接用寄存器地址访问。 */
#define DWT_CTRL      (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT    (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR         (*(volatile uint32_t *)0xE000EDFCUL)
#define DEMCR_TRCENA  (1UL << 24)
#define DWT_CYCCNTENA (1UL << 0)

static uint8_t s_dwt_ready = 0;

void DWT_Delay_Init(void)
{
    DEMCR |= DEMCR_TRCENA;          /* 使能 DWT 外设 */
    DWT_CYCCNT = 0;                 /* 清零周期计数器 */
    DWT_CTRL |= DWT_CYCCNTENA;      /* 使能周期计数器从 0 计数 */
    s_dwt_ready = 1;
}

/* 基于 DWT_CYCCNT 的精确 us 延时（轮询，不关中断、不动 SysTick） */
void DWT_Delay_us(uint32_t us)
{
    uint32_t start, elapsed, ticks;

    if (!s_dwt_ready) DWT_Delay_Init();

    ticks = us * (SystemCoreClock / 1000000UL);
    start = DWT_CYCCNT;
    do
    {
        elapsed = DWT_CYCCNT - start;   /* 利用 uint32 自然回绕 */
    } while (elapsed < ticks);
}

/* 纯软件空循环延时（保留给蜂鸣器方波等非精确场合；volatile 防止被优化） */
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
