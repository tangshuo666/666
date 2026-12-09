#include "bsp_beep.h"
#include "bsp_delay.h"

/* 蜂鸣器 GPIO 初始化：推挽输出，上电默认关闭 */
void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    BEEP_OFF();
}

/* 非阻塞方波：翻转 PA8 + 延时半周期 250us => 约 2kHz。
 * 用软件延时生成，不使用任何定时器。
 * 主循环按住 K2 时反复调用，松开调 BEEP_OFF()。 */
void BEEP_Tone(void)
{
    if (GPIO_ReadOutputDataBit(BEEP_PORT, BEEP_PIN) == Bit_SET)
        GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
    else
        GPIO_SetBits(BEEP_PORT, BEEP_PIN);
    Delay_us(250);
}

/* 阻塞式鸣叫 ms 毫秒：循环调用方波，结束后关闭 */
void BEEP_Beep(uint32_t ms)
{
    uint32_t i;
    uint32_t cycles = ms * 2;   /* 2kHz: 每 ms 约 2 个周期 */

    for (i = 0; i < cycles; i++)
    {
        BEEP_Tone();
    }
    BEEP_OFF();
}
