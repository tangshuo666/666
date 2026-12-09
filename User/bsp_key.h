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

/* 按键状态机：用于非阻塞的"按一下"检测 */
typedef struct
{
    uint8_t state;   /* 0=等待按下, 1=等待松手 */
    uint8_t cnt;     /* 消抖计数 */
} KEY_State_t;

void KEY_GPIO_Config(void);
/* 非阻塞：当前是否按住（按住返回 KEY_ON）*/
uint8_t KEY_Press(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
/* 阻塞式：按下并松手后返回 KEY_ON（长按只触发一次）*/
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
/* 非阻塞触发式：每个完整"按下-松手"返回一次 KEY_ON。
 * 需为每个按键传一个独立的 KEY_State_t 状态变量，不阻塞主循环。 */
uint8_t KEY_Click(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, KEY_State_t* st);

#endif /* __BSP_KEY_H */
