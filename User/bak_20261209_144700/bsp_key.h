#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 野火指南者按键引脚定义
 * K1 -> PA0 (按下为高电平，松开为低电平)
 * K2 -> PC13
 */
#define KEY1_PORT    GPIOA
#define KEY1_PIN     GPIO_Pin_0
#define KEY1_CLK     RCC_APB2Periph_GPIOA

#define KEY_ON       1
#define KEY_OFF      0

void KEY_GPIO_Config(void);
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);

#endif /* __BSP_KEY_H */
