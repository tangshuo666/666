#include "bsp_key.h"

/* 按键 GPIO 初始化：浮空输入
 * 指南者 K1(PA0)/K2(PC13) 外部电路已下拉，按下接 3.3V 为高电平
 */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_CLK | KEY2_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);
}

/* 非阻塞读取：按住返回 KEY_ON，否则 KEY_OFF */
uint8_t KEY_Press(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    return (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == SET) ? KEY_ON : KEY_OFF;
}

/* 阻塞式按键扫描：按下后等松手，长按只触发一次 */
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == SET)
    {
        while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == SET);  /* 松手检测 */
        return KEY_ON;
    }
    return KEY_OFF;
}
