#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"
#include "bsp_usart.h"

/* 野火指南者 —— 外部中断方式控制 RGB 灯与蜂鸣器（不使用任何定时器）
 *
 *   K1 (PA0,  EXTI0)  按一下 -> RGB 灯亮/灭状态翻转
 *   K2 (PC13, EXTI13) 按一下 -> 蜂鸣器响/停状态翻转
 *
 * 按键检测由外部中断完成：中断内软件消抖并置位事件标志，
 * 主循环只负责取事件、翻转状态、输出蜂鸣器软件方波。
 * 调试串口：USART1(PA9=TX/PA10=RX, 115200)。每次复位上电后向电脑发送
 * 一条提示信息；之后电脑发来的任意字符由 USART1 接收中断原样回显。
 * 延时全部由纯软件空循环实现，不使用 SysTick 或任何 TIM 定时器。
 */
int main(void)
{
    uint8_t led_on  = 0;     /* RGB 灯当前状态 */
    uint8_t beep_on = 0;     /* 蜂鸣器当前状态 */

    /* 野火模板启动文件已调用 SystemInit()，系统时钟 72MHz */
    Delay_Init();
    KEY_EXTI_Config();     /* K1=PA0->EXTI0, K2=PC13->EXTI13，上升沿中断 */
    RGB_GPIO_Config();     /* PB5/PB0/PB1 推挽输出，初始全灭 */
    BEEP_GPIO_Config();    /* PA8 推挽输出，初始关闭 */
    USART1_DebugInit();    /* USART1 115200，接收中断回显 */

    /* 每次复位后给电脑发一条提示信息 */
    USART1_SendString("\r\n=================================\r\n");
    USART1_SendString(" STM32 Ready. Baud=115200 8N1\r\n");
    USART1_SendString(" Type anything, it will be echoed.\r\n");
    USART1_SendString("=================================\r\n");

    while (1)
    {
        /* ---- K1 中断事件：切换 LED 亮灭 ---- */
        if (KEY_TakeEvent(KEY1))
        {
            led_on = !led_on;
            RGB_SetColor(led_on ? RGB_WHITE : 0);
        }

        /* ---- K2 中断事件：切换蜂鸣器响停 ---- */
        if (KEY_TakeEvent(KEY2))
            beep_on = !beep_on;

        if (beep_on)
            BEEP_Tone();              /* 持续输出方波，保持发声 */
        else
            BEEP_OFF();
    }
}
