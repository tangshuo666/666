#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"

/* 野火指南者 —— 按键触发式控制 LED 与蜂鸣器（不使用任何定时器）
 *
 *   按一下 K1 (PA0)   -> RGB 灯亮/灭状态翻转
 *   按一下 K2 (PC13)  -> 蜂鸣器响/停状态翻转
 *
 * 非阻塞边沿检测（带软件消抖），一次完整"按下-松手"触发一次。
 * 蜂鸣器响时用软件方波持续驱动，不与按键扫描互相阻塞。
 * 延时全部由纯软件空循环实现，不使用 SysTick 或任何 TIM 定时器。
 */
int main(void)
{
    KEY_State_t k1_state = {0, 0};
    KEY_State_t k2_state = {0, 0};
    uint8_t led_on  = 0;     /* RGB 灯当前状态 */
    uint8_t beep_on = 0;     /* 蜂鸣器当前状态 */

    /* 野火模板启动文件已调用 SystemInit()，系统时钟 72MHz */
    Delay_Init();
    KEY_GPIO_Config();     /* K1=PA0, K2=PC13 浮空输入 */
    RGB_GPIO_Config();     /* PB5/PB0/PB1 推挽输出，初始全灭 */
    BEEP_GPIO_Config();    /* PA8 推挽输出，初始关闭 */

    while (1)
    {
        /* ---- K1：按一下切换 LED 亮灭 ---- */
        if (KEY_Click(KEY1_PORT, KEY1_PIN, &k1_state) == KEY_ON)
        {
            led_on = !led_on;
            RGB_SetColor(led_on ? RGB_WHITE : 0);
        }

        /* ---- K2：按一下切换蜂鸣器响停 ---- */
        if (KEY_Click(KEY2_PORT, KEY2_PIN, &k2_state) == KEY_ON)
            beep_on = !beep_on;

        if (beep_on)
            BEEP_Tone();              /* 持续输出方波，保持发声 */
        else
            BEEP_OFF();
    }
}
