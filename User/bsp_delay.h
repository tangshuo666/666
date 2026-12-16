#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/* 时基：SysTick 每 1ms 中断一次，维护一个 32 位毫秒计数器。
 * 不使用任何 TIM 定时器。SysTick 属于 Cortex-M3 内核定时器，
 * 用于产生精准的 1ms 时基，红绿灯 500ms 闪烁由它计时。
 */
void Delay_Init(void);                 /* 初始化 SysTick 1ms 时基 */
uint32_t SysTick_GetTick(void);        /* 返回上电以来的毫秒数 */

/* 纯软件空循环延时（不依赖 SysTick，用于蜂鸣器方波等短延时） */
void Delay_ms(uint32_t nms);
void Delay_us(uint32_t nus);

#endif /* __BSP_DELAY_H */
