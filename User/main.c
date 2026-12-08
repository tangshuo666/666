#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_delay.h"

/* ===== 诊断开关 =====
 * 1 = 上电先响一声自检（推荐，便于确认蜂鸣器电平是否设对）
 * 0 = 关闭自检
 */
#define SELF_TEST      1

/* 三声节奏：两短一长（可自行修改），单位毫秒 */
static const uint16_t BEEP_TIMES[3] = {200, 200, 600};  /* 短、短、长 */
static const uint16_t BEEP_GAP      = 200;              /* 声与声之间的间隔 */

/* 播放三声提示音 */
static void BEEP_Play3(void)
{
    uint8_t i;
    for (i = 0; i < 3; i++)
    {
        BEEP_Beep(BEEP_TIMES[i]);   /* 响 */
        Delay_ms(BEEP_GAP);          /* 停 */
    }
}

int main(void)
{
    /* 野火模板的启动文件已调用 SystemInit()，系统时钟为 72MHz */
    Delay_Init();          /* 延时初始化 */
    KEY_GPIO_Config();     /* K1 -> PA0 */
    BEEP_GPIO_Config();    /* 蜂鸣器 -> PA8 */

#if SELF_TEST
    /* 上电自检：响三声（两短一长），响完即停。
     * 这是无源蜂鸣器方波驱动，声音清晰可闻。 */
    Delay_ms(300);
    BEEP_Play3();
#endif

    while (1)
    {
        /* 按下 K1（PA0 为高电平）后，蜂鸣器响三声 */
        if (KEY_Scan(KEY1_PORT, KEY1_PIN) == KEY_ON)
        {
            BEEP_Play3();
        }
    }
}
