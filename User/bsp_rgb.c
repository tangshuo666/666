#include "bsp_rgb.h"

/* RGB GPIO 初始化：推挽输出，上电默认全灭（高电平） */
void RGB_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RGB_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RGB_R_PIN | RGB_G_PIN | RGB_B_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    RGB_SetColor(0);   /* 全灭 */
}

/* 设置颜色：color 为 RGB_RED/GREEN/BLUE/... 的位或组合，0=全灭。
 * 共阳接法，低电平点亮，所以"选中"的灯输出低电平，其余高电平。 */
void RGB_SetColor(uint8_t color)
{
    if (color & RGB_RED)   RGB_R_ON();   else RGB_R_OFF();
    if (color & RGB_GREEN) RGB_G_ON();   else RGB_G_OFF();
    if (color & RGB_BLUE)  RGB_B_ON();   else RGB_B_OFF();
}
