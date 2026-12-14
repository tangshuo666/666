#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 野火指南者按键（外部下拉、按下接 3V3 为高电平）
 * K1 -> PA0  -> EXTI0
 * K2 -> PC13 -> EXTI13（与 EXTI10~15 共用 EXTI15_10_IRQn）
 * 均采用上升沿触发中断
 */
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0
#define KEY1_CLK        RCC_APB2Periph_GPIOA
#define KEY1_EXTI_LINE  EXTI_Line0
#define KEY1_IRQn       EXTI0_IRQn

#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13
#define KEY2_CLK        RCC_APB2Periph_GPIOC
#define KEY2_EXTI_LINE  EXTI_Line13
#define KEY2_IRQn       EXTI15_10_IRQn

#define KEY_ON          1
#define KEY_OFF         0

#define KEY1            0
#define KEY2            1

/* 初始化按键 GPIO + 外部中断（上升沿触发，中断内软件消抖，不使用定时器）*/
void KEY_EXTI_Config(void);

/* 取走一次“按一下”事件：返回 1 表示有事件并自动清除 */
uint8_t KEY_TakeEvent(uint8_t key);

#endif /* __BSP_KEY_H */
