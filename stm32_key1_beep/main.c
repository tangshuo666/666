#include "stm32f10x.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"

/* RGB 彩灯循环：红、绿、蓝、红绿、红蓝、绿蓝、红绿蓝
 * 颜色用 bsp_rgb.h 里的位标志组合，每色亮 1 秒，切换间短暂全灭。
 */
static const uint8_t COLOR_SEQ[7] = {
    RGB_RED,                                   /* 红 */
    RGB_GREEN,                                 /* 绿 */
    RGB_BLUE,                                  /* 蓝 */
    RGB_RED | RGB_GREEN,                       /* 红绿 = 黄 */
    RGB_RED | RGB_BLUE,                        /* 红蓝 = 品红 */
    RGB_GREEN | RGB_BLUE,                      /* 绿蓝 = 青 */
    RGB_RED | RGB_GREEN | RGB_BLUE             /* 红绿蓝 = 白 */
};
#define COLOR_COUNT  (sizeof(COLOR_SEQ) / sizeof(COLOR_SEQ[0]))

#define COLOR_MS     1000    /* 每种颜色点亮时长 */
#define BLANK_MS     150     /* 切换时全灭间隔，便于区分 */

int main(void)
{
    uint8_t i;

    /* 野火模板启动文件已调用 SystemInit()，系统时钟 72MHz */
    Delay_Init();
    RGB_GPIO_Config();     /* PB5/PB0/PB1 推挽输出，初始全灭 */

    while (1)
    {
        for (i = 0; i < COLOR_COUNT; i++)
        {
            RGB_SetColor(COLOR_SEQ[i]);   /* 点亮当前颜色 */
            Delay_ms(COLOR_MS);
            RGB_SetColor(0);              /* 全灭，形成间隔 */
            Delay_ms(BLANK_MS);
        }
    }
}
