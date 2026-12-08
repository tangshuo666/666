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

/* 鸣叫 ms 毫秒：输出约 2kHz 方波驱动无源蜂鸣器
 * 诊断确认指南者板载蜂鸣器为无源型：给直流电平只会"咔"一声，
 * 必须输出振荡方波才能持续发声。每半周期 250us -> 约 2kHz。
 */
void BEEP_Beep(uint32_t ms)
{
    uint32_t i;
    uint32_t cycles = ms * 2;   /* 2kHz: 每周期 500us, 每 ms 约 2 个周期 */

    for (i = 0; i < cycles; i++)
    {
        GPIO_SetBits(BEEP_PORT, BEEP_PIN);
        Delay_us(250);
        GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
        Delay_us(250);
    }

    BEEP_OFF();
}
