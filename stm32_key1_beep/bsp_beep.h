#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 野火指南者蜂鸣器：PA8，经 Q4 三极管驱动
 * 实测为无源蜂鸣器：必须输出方波才响（见 bsp_beep.c 的 BEEP_Beep）。
 * BEEP_ON/OFF 仅用于关闭状态（BEEP_OFF）和兼容，发声靠方波翻转。
 */
#define BEEP_ACTIVE_LEVEL   1

#define BEEP_PORT    GPIOA
#define BEEP_PIN     GPIO_Pin_8
#define BEEP_CLK     RCC_APB2Periph_GPIOA

#if (BEEP_ACTIVE_LEVEL == 1)
  #define BEEP_ON()    GPIO_SetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_OFF()   GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
#else
  #define BEEP_ON()    GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
  #define BEEP_OFF()   GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#endif

void BEEP_GPIO_Config(void);
void BEEP_Beep(uint32_t ms);

#endif /* __BSP_BEEP_H */
