#ifndef __BSP_RGB_H
#define __BSP_RGB_H

#include "stm32f10x.h"

/* 野火指南者 RGB 彩灯：共阳接 3V3，GPIO 低电平点亮、高电平熄灭
 *   LED_R -> PB5
 *   LED_G -> PB0
 *   LED_B -> PB1
 */
#define RGB_R_PORT   GPIOB
#define RGB_R_PIN    GPIO_Pin_5
#define RGB_G_PORT   GPIOB
#define RGB_G_PIN    GPIO_Pin_0
#define RGB_B_PORT   GPIOB
#define RGB_B_PIN    GPIO_Pin_1
#define RGB_CLK      RCC_APB2Periph_GPIOB

/* 单个灯：on=点亮(低电平)，off=熄灭(高电平) */
#define RGB_R_ON()   GPIO_ResetBits(RGB_R_PORT, RGB_R_PIN)
#define RGB_R_OFF()  GPIO_SetBits(RGB_R_PORT, RGB_R_PIN)
#define RGB_G_ON()   GPIO_ResetBits(RGB_G_PORT, RGB_G_PIN)
#define RGB_G_OFF()  GPIO_SetBits(RGB_G_PORT, RGB_G_PIN)
#define RGB_B_ON()   GPIO_ResetBits(RGB_B_PORT, RGB_B_PIN)
#define RGB_B_OFF()  GPIO_SetBits(RGB_B_PORT, RGB_B_PIN)

/* 7 种颜色组合（位标志）：红、绿、蓝、红绿、红蓝、绿蓝、红绿蓝 */
#define RGB_RED      (1 << 0)
#define RGB_GREEN    (1 << 1)
#define RGB_BLUE     (1 << 2)
#define RGB_YELLOW   (RGB_RED | RGB_GREEN)    /* 红+绿 = 黄 */
#define RGB_MAGENTA  (RGB_RED | RGB_BLUE)     /* 红+蓝 = 品红 */
#define RGB_CYAN     (RGB_GREEN | RGB_BLUE)   /* 绿+蓝 = 青 */
#define RGB_WHITE    (RGB_RED | RGB_GREEN | RGB_BLUE)

void RGB_GPIO_Config(void);
void RGB_SetColor(uint8_t color);

#endif /* __BSP_RGB_H */
