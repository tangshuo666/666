#include "bsp_lcd.h"
#include "bsp_fsmc.h"
#include "bsp_lcd_font.h"
#include "bsp_delay.h"

/*===========================================================
 * ILI9341 驱动实现
 * 延时用 bsp_delay 的软件循环（不碰 SysTick，与 FreeRTOS 兼容）
 *===========================================================*/

/* ILI9341 常用命令码 */
#define ILI9341_RESET      0x01
#define ILI9341_SLEEP_OUT  0x11
#define ILI9341_DISP_ON    0x29
#define ILI9341_CASET      0x2A    /* 列地址设置 */
#define ILI9341_RASET      0x2B    /* 行地址设置 */
#define ILI9341_RAMWR      0x2C    /* 写显存 */
#define ILI9341_MADCTL     0x36    /* 存储访问控制（方向） */
#define ILI9341_COLMOD     0x3A    /* 像素格式 */
#define ILI9341_PWCTR1     0xC0
#define ILI9341_PWCTR2     0xC1
#define ILI9341_VMCTR1     0xC5
#define ILI9341_GAMMA      0xE0
#define ILI9341_PGAMMA     0xE1

/* 背光/RST GPIO 初始化 */
static void LCD_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE, ENABLE);

    /* 背光 PD12：推挽输出，低电平亮 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    LCD_BL_OFF();                 /* 先灭背光，等初始化完成再点亮 */

    /* 复位 PE1：推挽输出 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
}

/* 硬复位：拉低 20ms 再拉高，等 120ms */
static void LCD_Reset(void)
{
    LCD_RST_HIGH(); Delay_ms(10);
    LCD_RST_LOW();  Delay_ms(20);
    LCD_RST_HIGH(); Delay_ms(120);
}

/* 写寄存器（命令 + 0~N 个参数） */
static void LCD_WriteReg(uint8_t reg, const uint8_t *data, uint8_t len)
{
    uint8_t i;
    LCD_WR_REG(reg);
    for (i = 0; i < len; i++)
    {
        LCD_WR_DATA(data[i]);
    }
}

/* ILI9341 初始化序列（野火指南者常用配置） */
static void LCD_InitSequence(void)
{
    LCD_WriteReg(ILI9341_RESET, 0, 0);       Delay_ms(120);

    LCD_WriteReg(ILI9341_SLEEP_OUT, 0, 0);   Delay_ms(120);

    /* 像素格式：16 位 RGB565 */
    LCD_WR_REG(ILI9341_COLMOD);
    LCD_WR_DATA(0x55);

    /* 方向：0x28 = 逆时针 90°（横屏）。改这里必须同步改 bsp_touch.h 的 TOUCH_SWAP_XY */
    LCD_WR_REG(ILI9341_MADCTL);
    LCD_WR_DATA(0x28);

    /* 电源与对比度 */
    {
        uint8_t d[] = {0x23, 0x10};  LCD_WriteReg(ILI9341_PWCTR1, d, 2);
    }
    {
        uint8_t d[] = {0x10};        LCD_WriteReg(ILI9341_PWCTR2, d, 1);
    }
    {
        uint8_t d[] = {0x28, 0x28, 0x0A}; LCD_WriteReg(ILI9341_VMCTR1, d, 3);
    }

    /* 正负伽马校正（提升色彩，可省略但建议保留） */
    {
        uint8_t d[] = {0x10,0x0E,0x02,0x03,0x0E,0x07,0x0A,0x04,0x0B,
                       0x06,0x0C,0x04,0x03,0x0D,0x16};
        LCD_WriteReg(ILI9341_GAMMA, d, 15);
    }
    {
        uint8_t d[] = {0x0D,0x11,0x04,0x05,0x02,0x07,0x08,0x04,0x0B,
                       0x09,0x0F,0x0B,0x0E,0x12,0x0D};
        LCD_WriteReg(ILI9341_PGAMMA, d, 15);
    }

    LCD_WriteReg(ILI9341_DISP_ON, 0, 0);     Delay_ms(120);
}

void LCD_Init(void)
{
    LCD_GPIO_Config();
    FSMC_LCD_Init();
    LCD_Reset();
    LCD_InitSequence();
    LCD_Clear(LCD_COLOR_BLACK);
    LCD_BL_ON();                    /* 初始化全部完成后再开背光 */
}

/* 设置窗口：后续写显存都落在这个矩形内 */
static void LCD_SetWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    uint16_t x1 = x, x2 = x + w - 1;
    uint16_t y1 = y, y2 = y + h - 1;

    LCD_WR_REG(ILI9341_CASET);
    LCD_WR_DATA(x1 >> 8); LCD_WR_DATA(x1 & 0xFF);
    LCD_WR_DATA(x2 >> 8); LCD_WR_DATA(x2 & 0xFF);

    LCD_WR_REG(ILI9341_RASET);
    LCD_WR_DATA(y1 >> 8); LCD_WR_DATA(y1 & 0xFF);
    LCD_WR_DATA(y2 >> 8); LCD_WR_DATA(y2 & 0xFF);

    LCD_WR_REG(ILI9341_RAMWR);
}

/* 画一个点：把窗口设为 1x1 再写一个颜色 */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    LCD_SetWindow(x, y, 1, 1);
    LCD_DATA_ADDR = color;
}

/* 矩形填充：连续写显存，效率高 */
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t i, total;
    if (w == 0 || h == 0) return;
    if (x + w > LCD_WIDTH || y + h > LCD_HEIGHT) return;

    LCD_SetWindow(x, y, w, h);
    total = (uint32_t)w * h;
    for (i = 0; i < total; i++)
    {
        LCD_DATA_ADDR = color;
    }
}

void LCD_Clear(uint16_t color)
{
    LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

/* 画直线（Bresenham 算法，用于卡片边框装饰） */
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    int16_t dx = (x2 > x1) ? (x2 - x1) : (x1 - x2);
    int16_t dy = (y2 > y1) ? (y2 - y1) : (y1 - y2);
    int16_t sx = (x1 < x2) ? 1 : -1;
    int16_t sy = (y1 < y2) ? 1 : -1;
    int16_t err = dx - dy;

    while (1)
    {
        LCD_DrawPoint(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        {
            int16_t e2 = err * 2;
            if (e2 > -dy) { err -= dy; x1 += sx; }
            if (e2 <  dx) { err += dx; y1 += sy; }
        }
    }
}

/* 查找字符点阵，找不到返回空格 */
static const Font5x7_TypeDef *LCD_FindFont(char ch)
{
    uint16_t i;
    for (i = 0; i < FONT_COUNT; i++)
    {
        if (g_font_5x7[i].ch == ch) return &g_font_5x7[i];
    }
    return &g_font_5x7[0];   /* 空格 */
}

/* 显示单个 5x7 字符，scale 放大倍数（1 或 2） */
void LCD_ShowChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint8_t scale)
{
    const Font5x7_TypeDef *f = LCD_FindFont(ch);
    uint8_t col, row, px, py;
    uint8_t s = (scale == 0) ? 1 : scale;

    for (col = 0; col < 5; col++)
    {
        for (row = 0; row < 7; row++)
        {
            if (f->col[col] & (1 << row))
            {
                for (px = 0; px < s; px++)
                {
                    for (py = 0; py < s; py++)
                    {
                        LCD_DrawPoint(x + col * s + px, y + row * s + py, color);
                    }
                }
            }
        }
    }
}

/* 显示字符串：每个字符宽 6*s（5 列 + 1 列间隔） */
void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint8_t scale)
{
    uint8_t s = (scale == 0) ? 1 : scale;
    uint16_t cx = x;
    while (*str)
    {
        LCD_ShowChar(cx, y, *str, color, scale);
        cx += 6 * s;
        str++;
    }
}

/* 显示 0~99 的数字（固定两位，不足补 0） */
void LCD_ShowNum(uint16_t x, uint16_t y, uint8_t num, uint16_t color, uint8_t scale)
{
    char buf[3];
    buf[0] = '0' + (num / 10) % 10;
    buf[1] = '0' + (num % 10);
    buf[2] = '\0';
    LCD_ShowString(x, y, buf, color, scale);
}

/*-----------------------------------------------------------
 * 卡片式仪表盘布局（横屏 320x240）
 *   顶部标题栏  y=0~30
 *   湿度卡片    x=10~150, y=40~120
 *   温度卡片    x=170~310, y=40~120
 *   触摸坐标    x=10~310, y=135~160
 *   两个按键    y=175~225（左 LED / 右 BEEP）
 *-----------------------------------------------------------*/
void LCD_DrawDashboard(void)
{
    LCD_Clear(LCD_COLOR_DARKBLUE);

    /* 标题栏 */
    LCD_FillRect(0, 0, LCD_WIDTH, 28, LCD_COLOR_CYAN);
    LCD_ShowString(60, 8, "STM32 WEATHER", LCD_COLOR_BLACK, 2);

    /* 湿度卡片 */
    LCD_FillRect(10, 40, 140, 80, LCD_COLOR_WHITE);
    LCD_ShowString(25, 50, "HUMIDITY", LCD_COLOR_BLACK, 2);
    LCD_FillRect(25, 78, 110, 4, LCD_COLOR_CYAN);   /* 分隔线 */
    LCD_ShowString(30, 92, "HUM:", LCD_COLOR_DARKBLUE, 2);

    /* 温度卡片 */
    LCD_FillRect(170, 40, 140, 80, LCD_COLOR_WHITE);
    LCD_ShowString(185, 50, "TEMP", LCD_COLOR_BLACK, 2);
    LCD_FillRect(185, 78, 110, 4, LCD_COLOR_RED);
    LCD_ShowString(190, 92, "TEMP:", LCD_COLOR_DARKBLUE, 2);

    /* 触摸坐标 + 步数区（灰条一分为二：左 TP 坐标，右 STEP 步数） */
    LCD_FillRect(10, 135, 300, 30, LCD_COLOR_GRAY);
    LCD_ShowString(20, 143, "TP:", LCD_COLOR_WHITE, 2);
    LCD_ShowString(180, 143, "STEP:", LCD_COLOR_WHITE, 2);  /* 步数标签 */

    /* 左侧触摸键：LED */
    LCD_FillRect(10, 175, 140, 50, LCD_COLOR_RED);
    LCD_ShowString(45, 192, "LED", LCD_COLOR_WHITE, 2);

    /* 右侧触摸键：BEEP */
    LCD_FillRect(170, 175, 140, 50, LCD_COLOR_RED);
    LCD_ShowString(195, 192, "BEEP", LCD_COLOR_WHITE, 2);
}

/* 只刷新湿度数字区域（先擦后写，避免整屏闪烁） */
void LCD_UpdateHumidity(uint8_t humi)
{
    LCD_FillRect(98, 92, 46, 16, LCD_COLOR_WHITE);
    LCD_ShowNum(100, 92, humi, LCD_COLOR_DARKBLUE, 2);
    LCD_ShowString(124, 92, "%", LCD_COLOR_DARKBLUE, 2);
}

/* 只刷新温度数字区域 */
void LCD_UpdateTemp(uint8_t temp)
{
    LCD_FillRect(250, 92, 52, 16, LCD_COLOR_WHITE);
    LCD_ShowNum(255, 92, temp, LCD_COLOR_DARKBLUE, 2);
    LCD_ShowString(279, 92, "C", LCD_COLOR_DARKBLUE, 2);
}

/* 刷新触摸坐标：xx,yy 格式，固定擦除整条 */
void LCD_UpdateTouch(uint16_t x, uint16_t y)
{
    /* 只擦左半边（x=56~170），别把右侧 STEP 步数擦掉 */
    LCD_FillRect(56, 143, 114, 16, LCD_COLOR_GRAY);
    LCD_ShowNum(58, 143, (uint8_t)(x / 10), LCD_COLOR_WHITE, 2);
    LCD_ShowNum(82, 143, (uint8_t)(x % 10), LCD_COLOR_WHITE, 2);
    LCD_ShowString(106, 143, ",", LCD_COLOR_WHITE, 2);
    LCD_ShowNum(118, 143, (uint8_t)(y / 10), LCD_COLOR_WHITE, 2);
    LCD_ShowNum(142, 143, (uint8_t)(y % 10), LCD_COLOR_WHITE, 2);
}

/* 刷新步数：4 位数字，固定擦除 x=242~290 区域 */
void LCD_UpdateSteps(uint16_t steps)
{
    char buf[5];
    uint16_t n = steps > 9999 ? 9999 : steps;   /* 上限保护 */

    buf[0] = '0' + (n / 1000) % 10;
    buf[1] = '0' + (n / 100)  % 10;
    buf[2] = '0' + (n / 10)   % 10;
    buf[3] = '0' + (n)        % 10;
    buf[4] = '\0';

    LCD_FillRect(242, 143, 50, 16, LCD_COLOR_GRAY);
    LCD_ShowString(242, 143, buf, LCD_COLOR_YELLOW, 2);  /* 黄色数字醒目 */
}

/* 刷新两个触摸按键颜色：开=绿，关=红 */
void LCD_UpdateButtons(uint8_t led_on, uint8_t beep_on)
{
    LCD_FillRect(10, 175, 140, 50, led_on  ? LCD_COLOR_GREEN : LCD_COLOR_RED);
    LCD_ShowString(45, 192, "LED", LCD_COLOR_WHITE, 2);
    LCD_FillRect(170, 175, 140, 50, beep_on ? LCD_COLOR_GREEN : LCD_COLOR_RED);
    LCD_ShowString(195, 192, "BEEP", LCD_COLOR_WHITE, 2);
}
