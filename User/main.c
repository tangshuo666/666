#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"
#include "bsp_usart.h"

/* 野火指南者 —— 多任务演示（SysTick 精准时基，不使用任何 TIM 定时器）
 *
 * 任务一：红绿灯每 500ms 交替闪烁（红亮/绿亮），由 SysTick 1ms 时基精准计时。
 * 任务二：串口 USART1(115200) 手动控制：
 *           '1' -> 蜂鸣器响      '2' -> 蜂鸣器停
 *           '3' -> RGB 灯常亮    '4' -> RGB 灯灭
 *           '5' -> 恢复红绿灯自动闪烁
 *
 * 按键（外部中断，保留）：K1 切 RGB 灯常亮/灭；K2 切蜂鸣器响/停。
 * LED 有 3 种模式：自动闪烁(AUTO) / 常亮(ON) / 常灭(OFF)，
 * 串口 3、4 与 K1 会切到手动模式，串口 5 回到自动闪烁。
 */
#define LED_MODE_AUTO   0
#define LED_MODE_ON     1
#define LED_MODE_OFF    2

#define BLINK_INTERVAL  500    /* 红绿灯闪烁周期：500ms */

int main(void)
{
    uint8_t led_mode = LED_MODE_AUTO;  /* 上电默认：红绿灯自动闪烁 */
    uint8_t beep_on  = 0;              /* 蜂鸣器状态 */
    uint8_t green    = 0;              /* 0=红灯亮, 1=绿灯亮 */
    uint32_t last_blink = 0;           /* 上次翻转的毫秒时刻 */
    uint8_t cmd;

    /* 野火模板启动文件已调用 SystemInit()，系统时钟 72MHz */
    Delay_Init();          /* SysTick 1ms 时基 */
    KEY_EXTI_Config();     /* K1=PA0->EXTI0, K2=PC13->EXTI13，上升沿中断 */
    RGB_GPIO_Config();     /* PB5/PB0/PB1 推挽输出，初始全灭 */
    BEEP_GPIO_Config();    /* PA8 推挽输出，初始关闭 */
    USART1_DebugInit();    /* USART1 115200，接收中断 */

    /* 每次复位后给电脑发一条提示信息 */
    USART1_SendString("\r\n=================================\r\n");
    USART1_SendString(" STM32 Ready. Baud=115200 8N1\r\n");
    USART1_SendString(" 1=Beep ON  2=Beep OFF\r\n");
    USART1_SendString(" 3=LED ON   4=LED OFF  5=Auto blink\r\n");
    USART1_SendString(" Red/Green blink every 500ms by SysTick\r\n");
    USART1_SendString("=================================\r\n");

    last_blink = SysTick_GetTick();

    while (1)
    {
        /* ---- 串口命令：1蜂鸣器响 2停 3灯亮 4灯灭 5恢复闪烁 ---- */
        cmd = USART1_GetCmd();
        if (cmd)
        {
            switch (cmd)
            {
                case '1':
                    beep_on = 1;
                    break;
                case '2':
                    beep_on = 0;
                    BEEP_OFF();
                    break;
                case '3':
                    led_mode = LED_MODE_ON;
                    RGB_SetColor(RGB_WHITE);      /* RGB 全亮 */
                    break;
                case '4':
                    led_mode = LED_MODE_OFF;
                    RGB_SetColor(0);              /* 全灭 */
                    break;
                case '5':
                    led_mode = LED_MODE_AUTO;     /* 恢复自动闪烁 */
                    break;
                default:
                    break;
            }
        }

        /* ---- K1 中断事件：切换 LED 常亮/灭（手动模式）---- */
        if (KEY_TakeEvent(KEY1))
        {
            if (led_mode == LED_MODE_ON)
            {
                led_mode = LED_MODE_OFF;
                RGB_SetColor(0);
            }
            else
            {
                led_mode = LED_MODE_ON;
                RGB_SetColor(RGB_WHITE);
            }
        }

        /* ---- K2 中断事件：切换蜂鸣器响停 ---- */
        if (KEY_TakeEvent(KEY2))
        {
            beep_on = !beep_on;
            if (!beep_on)
                BEEP_OFF();
        }

        /* ---- 任务一：SysTick 精准 500ms 红绿灯交替闪烁 ---- */
        if (led_mode == LED_MODE_AUTO &&
            (SysTick_GetTick() - last_blink) >= BLINK_INTERVAL)
        {
            last_blink = SysTick_GetTick();
            green = !green;
            RGB_SetColor(green ? RGB_GREEN : RGB_RED);  /* 红/绿交替 */
        }

        /* ---- 蜂鸣器软件方波（保持发声，不占用 TIM）---- */
        if (beep_on)
            BEEP_Tone();
        else
            BEEP_OFF();
    }
}
