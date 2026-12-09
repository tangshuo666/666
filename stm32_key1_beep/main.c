#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"

/* 野火指南者 —— 按键控制 LED 与蜂鸣器（不使用任何定时器）
 *
 *   按住 K1 (PA0)  -> RGB 灯全亮（白色）
 *   松开 K1        -> RGB 灯熄灭
 *   按住 K2 (PC13) -> 蜂鸣器响（软件方波）
 *   松开 K2        -> 蜂鸣器停
 *
 * 两个按键在同一个 while 循环里同时扫描，按住期间持续响应，
 * 延时全部由纯软件空循环实现（Delay_us/Delay_ms），
 * 不使用 SysTick，也不使用 TIM2/3/4 等任何硬件定时器。
 */
int main(void)
{
    /* 野火模板启动文件已调用 SystemInit()，系统时钟 72MHz */
    Delay_Init();
    KEY_GPIO_Config();     /* K1=PA0, K2=PC13 浮空输入 */
    RGB_GPIO_Config();     /* PB5/PB0/PB1 推挽输出，初始全灭 */
    BEEP_GPIO_Config();    /* PA8 推挽输出，初始关闭 */

    while (1)
    {
        /* ---- K1 控制 RGB LED：按住亮、松开灭 ---- */
        if (KEY_Press(KEY1_PORT, KEY1_PIN) == KEY_ON)
            RGB_SetColor(RGB_WHITE);      /* 红绿蓝全亮 = 白 */
        else
            RGB_SetColor(0);              /* 全灭 */

        /* ---- K2 控制蜂鸣器：按住响、松开停 ---- */
        if (KEY_Press(KEY2_PORT, KEY2_PIN) == KEY_ON)
            BEEP_Tone();                  /* 翻转一次 PA8，产生方波 */
        else
            BEEP_OFF();
    }
}
