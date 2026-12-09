#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 野火指南者蜂鸣器：PA8，经 Q4 三极管驱动
 * 实测为无源蜂鸣器：必须输出方波才响（直流只会"咔"一声）。
 */
#define BEEP_PORT    GPIOA
#define BEEP_PIN     GPIO_Pin_8
#define BEEP_CLK     RCC_APB2Periph_GPIOA

/* 关闭：输出低电平 */
#define BEEP_OFF()   GPIO_ResetBits(BEEP_PORT, BEEP_PIN)

void BEEP_GPIO_Config(void);
/* 非阻塞方波：每调用一次翻转一次电平并延时半周期（约 2kHz）。
 * 主循环按住 K2 时反复调用即可持续发声，松开时调 BEEP_OFF()。 */
void BEEP_Tone(void);
/* 阻塞式鸣叫 ms 毫秒（保留接口）*/
void BEEP_Beep(uint32_t ms);

#endif /* __BSP_BEEP_H */
