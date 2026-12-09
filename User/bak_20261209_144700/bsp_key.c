#include "bsp_key.h"

/* 按键 GPIO 初始化：浮空输入
 * 指南者 K1(PA0)/K2(PC13) 外部电路已下拉，按下接 3.3V 为高电平
 */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);
}

/* 按键扫描：按下返回 KEY_ON，否则返回 KEY_OFF
 * 带松手检测，长按只触发一次
 */
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON)
    {
        while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON);  /* 松手检测 */
        return KEY_ON;
    }
    return KEY_OFF;
}
