#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 野火指南者按键引脚定义（原理图确认，均外部下拉、按下接 3V3 为高电平）
 * K1 -> PA0
 * K2 -> PC13
 */
#define KEY1_PORT    GPIOA
#define KEY1_PIN     GPIO_Pin_0
#define KEY1_CLK     RCC_APB2Periph_GPIOA

#define KEY2_PORT    GPIOC
#define KEY2_PIN     GPIO_Pin_13
#define KEY2_CLK     RCC_APB2Periph_GPIOC

#define KEY_ON       1
#define KEY_OFF      0

void KEY_GPIO_Config(void);
/* 非阻塞：当前是否按住（按住返回 KEY_ON）*/
uint8_t KEY_Press(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
/* 阻塞式：按下并松手后返回 KEY_ON（长按只触发一次）*/
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);

#endif /* __BSP_KEY_H */
