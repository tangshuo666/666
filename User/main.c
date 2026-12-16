#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

/* 野火指南者 —— 多任务演示（SysTick 精准时基，不使用任何 TIM 定时器）
 *
 * 任务一：红绿灯每 500ms 交替闪烁（红亮/绿亮），由 SysTick 1ms 时基精准计时。
 * 任务二：串口 USART1(115200) 手动控制：
 *           '1' -> 蜂鸣器响      '2' -> 蜂鸣器停
 *           '3' -> RGB 灯常亮    '4' -> RGB 灯灭
 *           '5' -> 恢复红绿灯自动闪烁
 * 任务三：DHT11 温湿度（DATA=PE6）每 2 秒采集一次，实时打印到串口调试界面。
 *         按奥松说明书：上电等待 2s 初始化，通信间隔 >=2s，连续读 2 次取最新值。
 *
 * 按键（外部中断，保留）：K1 切 RGB 灯常亮/灭；K2 切蜂鸣器响/停。
 */
#define LED_MODE_AUTO   0
#define LED_MODE_ON     1
#define LED_MODE_OFF    2

#define BLINK_INTERVAL  500
#define DHT11_INTERVAL  2000

static void Send2Digit(uint8_t n)
{
    USART1_SendByte('0' + (n / 10) % 10);
    USART1_SendByte('0' + (n % 10));
}

/* 读温湿度并上报到串口。说明书建议连续读 2 次取最新（每次读触发一次采样） */
static void ReportDHT11(void)
{
    uint8_t t = 0, h = 0;
    uint8_t i, ok = 0;

    for (i = 0; i < 2; i++)
    {
        if (DHT11_ReadData(&t, &h) == 0)
            ok = 1;
    }

    if (ok)
    {
        USART1_SendString("Temp: "); Send2Digit(t);
        USART1_SendString(" C   Humi: "); Send2Digit(h);
        USART1_SendString(" %\r\n");
    }
    else
    {
        USART1_SendString("DHT11 error (check PE6 wiring)\r\n");
    }
}

int main(void)
{
    uint8_t led_mode = LED_MODE_AUTO;
    uint8_t beep_on  = 0;
    uint8_t green    = 0;
    uint32_t last_blink = 0;
    uint32_t last_dht  = 0;
    uint8_t cmd;

    Delay_Init();
    KEY_EXTI_Config();
    RGB_GPIO_Config();
    BEEP_GPIO_Config();
    USART1_DebugInit();
    DHT11_Init();

    USART1_SendString("\r\n=================================\r\n");
    USART1_SendString(" STM32 Ready. Baud=115200 8N1\r\n");
    USART1_SendString(" 1=Beep ON  2=Beep OFF\r\n");
    USART1_SendString(" 3=LED ON   4=LED OFF  5=Auto blink\r\n");
    USART1_SendString(" Red/Green blink every 500ms by SysTick\r\n");
    USART1_SendString(" DHT11 temp/humi every 2s on PE6\r\n");
    USART1_SendString("=================================\r\n");

    /* DHT11 上电后需等待 >=2s 完成初始化，期间保持总线空闲 */
    USART1_SendString("DHT11 warming up 2s...\r\n");
    {
        uint32_t warm_start = SysTick_GetTick();
        while ((SysTick_GetTick() - warm_start) < 2100)
        {
            /* 蜂鸣器保持关闭，等待传感器稳定 */
        }
    }

    last_blink = SysTick_GetTick();
    last_dht = SysTick_GetTick();   /* 之后每 2s 上报一次 */

    while (1)
    {
        cmd = USART1_GetCmd();
        if (cmd)
        {
            switch (cmd)
            {
                case '1': beep_on = 1; break;
                case '2': beep_on = 0; BEEP_OFF(); break;
                case '3': led_mode = LED_MODE_ON;  RGB_SetColor(RGB_WHITE); break;
                case '4': led_mode = LED_MODE_OFF; RGB_SetColor(0); break;
                case '5': led_mode = LED_MODE_AUTO; break;
                default: break;
            }
        }

        if (KEY_TakeEvent(KEY1))
        {
            if (led_mode == LED_MODE_ON) { led_mode = LED_MODE_OFF; RGB_SetColor(0); }
            else                         { led_mode = LED_MODE_ON;  RGB_SetColor(RGB_WHITE); }
        }

        if (KEY_TakeEvent(KEY2))
        {
            beep_on = !beep_on;
            if (!beep_on) BEEP_OFF();
        }

        if (led_mode == LED_MODE_AUTO &&
            (SysTick_GetTick() - last_blink) >= BLINK_INTERVAL)
        {
            last_blink = SysTick_GetTick();
            green = !green;
            RGB_SetColor(green ? RGB_GREEN : RGB_RED);
        }

        if ((SysTick_GetTick() - last_dht) >= DHT11_INTERVAL)
        {
            last_dht = SysTick_GetTick();
            ReportDHT11();
        }

        if (beep_on) BEEP_Tone();
        else         BEEP_OFF();
    }
}
