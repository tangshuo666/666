#include "bsp_touch.h"
#include "bsp_delay.h"
#include "bsp_lcd.h"   /* 用 LCD_WIDTH / LCD_HEIGHT 做坐标映射 */

/*===========================================================
 * XPT2046 软件模拟 SPI 实现
 *
 * 时序：先发 8 位控制字，再读 12 位 AD 值。
 * 每次读数前先丢弃 1 位空位，再读 12 位有效数据。
 *===========================================================*/

/* 引脚宏：DCLK=PE0  DIN=PE2  DOUT=PE4  CS=PD13  PENIRQ=PE3 */
#define TCLK_PORT   GPIOE
#define TCLK_PIN    GPIO_Pin_0
#define TDIN_PORT   GPIOE
#define TDIN_PIN    GPIO_Pin_2
#define TDOUT_PORT  GPIOE
#define TDOUT_PIN   GPIO_Pin_4
#define TCS_PORT    GPIOD
#define TCS_PIN     GPIO_Pin_13
#define TPEN_PORT   GPIOE
#define TPEN_PIN    GPIO_Pin_3

#define TCLK_HIGH()  GPIO_SetBits(TCLK_PORT, TCLK_PIN)
#define TCLK_LOW()   GPIO_ResetBits(TCLK_PORT, TCLK_PIN)
#define TDIN_HIGH()  GPIO_SetBits(TDIN_PORT, TDIN_PIN)
#define TDIN_LOW()   GPIO_ResetBits(TDIN_PORT, TDIN_PIN)
#define TDOUT_READ() GPIO_ReadInputDataBit(TDOUT_PORT, TDOUT_PIN)
#define TCS_LOW()    GPIO_ResetBits(TCS_PORT, TCS_PIN)
#define TCS_HIGH()   GPIO_SetBits(TCS_PORT, TCS_PIN)

void TOUCH_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE | RCC_APB2Periph_GPIOD, ENABLE);

    /* DCLK(PE0) / DIN(PE2) / CS(PD13)：推挽输出 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = TCLK_PIN | TDIN_PIN;
    GPIO_Init(TCLK_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = TCS_PIN;
    GPIO_Init(TCS_PORT, &GPIO_InitStructure);
    TCS_HIGH();                 /* 片选默认高（不选中） */
    TCLK_LOW();                 /* 时钟空闲为低 */

    /* DOUT(PE4) / PENIRQ(PE3)：上拉输入 */
    GPIO_InitStructure.GPIO_Pin  = TDOUT_PIN | TPEN_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(TDOUT_PORT, &GPIO_InitStructure);
}

/* 模拟 SPI：发 1 位 + 收 1 位（全双工） */
static uint8_t TOUCH_SPI_WriteRead(uint8_t byte)
{
    uint8_t i, recv = 0;
    for (i = 0; i < 8; i++)
    {
        /* 上升沿输出数据（MSB 先发） */
        if (byte & 0x80) TDIN_HIGH(); else TDIN_LOW();
        byte <<= 1;

        TCLK_LOW();
        Delay_us(2);
        TCLK_HIGH();            /* 上升沿：芯片采样 DIN */
        Delay_us(2);

        /* 下降沿读取 DOUT */
        TCLK_LOW();
        Delay_us(2);
        recv <<= 1;
        if (TDOUT_READ()) recv |= 0x01;
    }
    return recv;
}

/* 读某一轴原始 12 位 AD 值 */
static uint16_t TOUCH_ReadAxis(uint8_t cmd)
{
    uint16_t value;
    uint8_t dummy;

    TCS_LOW();
    TOUCH_SPI_WriteRead(cmd);       /* 发送控制字 */

    Delay_us(10);
    dummy = TOUCH_SPI_WriteRead(0x00);   /* 丢弃第一个空位 */
    (void)dummy;

    value = TOUCH_SPI_WriteRead(0x00);   /* 高 8 位 */
    value <<= 4;
    dummy = TOUCH_SPI_WriteRead(0x00);   /* 低 4 位 */
    value |= (dummy >> 4);

    TCS_HIGH();
    return value & 0x0FFF;          /* 只取 12 位 */
}

/* 读取按下坐标：返回 1=成功，0=未按下
 * 原始 XPT2046 输出：X 轴 0~4095 对应屏幕宽，Y 轴 0~4095 对应屏幕高。
 * 这里做简单线性映射到 320x240，并按 TOUCH_SWAP_XY 交换。 */
uint8_t TOUCH_ReadXY(uint16_t *x, uint16_t *y)
{
    uint16_t raw_x, raw_y, tx, ty;

    if (!TOUCH_PRESSED()) return 0;         /* 未按下 */

    raw_x = TOUCH_ReadAxis(TOUCH_CMD_X);
    raw_y = TOUCH_ReadAxis(TOUCH_CMD_Y);

/* 原始 AD 值映射到屏幕像素；XPT2046 的原始坐标可能上下颠倒，
 * 若烧录后触摸位置镜像，把下面两行的 (4096 - raw) 与 raw 互换即可校准。 */
#if TOUCH_SWAP_XY
    /* 逆时针 90°：交换 XY */
    tx = (uint16_t)((uint32_t)raw_y * LCD_WIDTH / 4096);
    ty = (uint16_t)((uint32_t)(4096 - raw_x) * LCD_HEIGHT / 4096);
#else
    tx = (uint16_t)((uint32_t)raw_x * LCD_WIDTH / 4096);
    ty = (uint16_t)((uint32_t)(4096 - raw_y) * LCD_HEIGHT / 4096);
#endif

    *x = tx;
    *y = ty;
    return 1;
}

/* 根据坐标判断落在哪个触摸按键 */
uint8_t TOUCH_GetKey(uint16_t x, uint16_t y)
{
    if (y < TOUCH_BTN_Y0 || y > TOUCH_BTN_Y1) return TOUCH_KEY_NONE;

    if (x >= TOUCH_BTN_L_X0 && x <= TOUCH_BTN_L_X1) return TOUCH_KEY_LED;
    if (x >= TOUCH_BTN_R_X0 && x <= TOUCH_BTN_R_X1) return TOUCH_KEY_BEEP;

    return TOUCH_KEY_NONE;
}
