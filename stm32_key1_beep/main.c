#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_delay.h"

/* ===== 诊断开关 =====
 * 1 = 上电先播放一遍 SOS 自检
 * 0 = 关闭自检
 */
#define SELF_TEST      1

/* ===== SOS 求救信号（莫尔斯电码 ... --- ...）=====
 * 点(dot)  = 200ms
 * 划(dash) = 600ms（标准莫尔斯：划 = 3 倍点长）
 * 同字母内音间隔 = 200ms，字母之间间隔 = 600ms（3 倍点长）
 */
#define SOS_DOT_MS      200
#define SOS_DASH_MS     600
#define SOS_GAP_MS      200
#define SOS_LETTER_GAP  600

/* 每个元素：响的时长 + 响完后的停顿 */
typedef struct {
    uint16_t beep_ms;
    uint16_t gap_ms;
} SOS_Element;

static const SOS_Element SOS_SEQ[] = {
    /* S: . . . */
    { SOS_DOT_MS,  SOS_GAP_MS },
    { SOS_DOT_MS,  SOS_GAP_MS },
    { SOS_DOT_MS,  SOS_LETTER_GAP },
    /* O: - - - */
    { SOS_DASH_MS, SOS_GAP_MS },
    { SOS_DASH_MS, SOS_GAP_MS },
    { SOS_DASH_MS, SOS_LETTER_GAP },
    /* S: . . . */
    { SOS_DOT_MS,  SOS_GAP_MS },
    { SOS_DOT_MS,  SOS_GAP_MS },
    { SOS_DOT_MS,  SOS_GAP_MS },
};
#define SOS_LEN  (sizeof(SOS_SEQ) / sizeof(SOS_SEQ[0]))

/* 播放 SOS：三短、三长、三短 */
static void BEEP_PlaySOS(void)
{
    uint8_t i;
    for (i = 0; i < SOS_LEN; i++)
    {
        BEEP_Beep(SOS_SEQ[i].beep_ms);   /* 响 */
        Delay_ms(SOS_SEQ[i].gap_ms);      /* 停 */
    }
}

int main(void)
{
    /* 野火模板的启动文件已调用 SystemInit()，系统时钟为 72MHz */
    Delay_Init();          /* 延时初始化 */
    KEY_GPIO_Config();     /* K1 -> PA0 */
    BEEP_GPIO_Config();    /* 蜂鸣器 -> PA8 */

#if SELF_TEST
    /* 上电自检：播放一遍 SOS，响完即停 */
    Delay_ms(300);
    BEEP_PlaySOS();
#endif

    while (1)
    {
        /* 按下 K1（PA0 为高电平）后，播放 SOS 求救信号 */
        if (KEY_Scan(KEY1_PORT, KEY1_PIN) == KEY_ON)
        {
            BEEP_PlaySOS();
        }
    }
}
