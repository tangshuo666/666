#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/* 说明：引入 FreeRTOS 后，SysTick 由 FreeRTOS 内核独占作为 1ms tick，
 * 本模块不再配置/占用 SysTick。需要毫秒级阻塞请用 FreeRTOS 的 vTaskDelay。 */

/* 裸机软件空循环延时（无需定时器，仅用于极短等待；任务中优先用 vTaskDelay） */
void Delay_us(uint32_t nus);
void Delay_ms(uint32_t nms);

/* DWT 周期计数器精确 us 延时：独立于 SysTick，供 DHT11 单总线时序使用。
 * 使用前调用 DWT_Delay_Init() 使能计数。72MHz 下分辨率约 14ns。 */
void DWT_Delay_Init(void);
void DWT_Delay_us(uint32_t us);

#endif /* __BSP_DELAY_H */
