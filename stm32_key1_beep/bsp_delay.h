#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/* 纯软件空循环延时：不使用 SysTick，也不使用任何 TIM 定时器。
 * 依赖 SystemInit() 把系统时钟设为 72MHz（与定时器无关，仅主频）。
 * 精度要求不高，仅供按键扫描与蜂鸣器方波使用。
 */
void Delay_Init(void);
void Delay_ms(uint32_t nms);
void Delay_us(uint32_t nus);

#endif /* __BSP_DELAY_H */
