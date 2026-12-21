#ifndef __BSP_LCD_H
#define __BSP_LCD_H

#include "stm32f10x.h"

/*===========================================================
 * ILI9341 液晶屏驱动（16 位 FSMC 并口，野火指南者）
 *
 * 分辨率：240x320 像素；本工程设为逆时针 90°（横屏）
 *   横屏后逻辑坐标：宽 320、高 240
 * 方向由 MADCTL 控制：0x08=竖屏0° 0x28=逆时针90°
 *                     0xE8=顺时针90° 0xC8=180°
 *   改方向时必须同步改 bsp_touch.h 里的 TOUCH_SWAP_XY
 *
 * 引脚：RST=PE1  背光 BL=PD12（低电平亮！）
 *===========================================================*/
#define LCD_WIDTH    320
#define LCD_HEIGHT   240

/* RGB565 颜色（5-6-5 位） */
#define LCD_COLOR_BLACK    0x0000
#define LCD_COLOR_WHITE    0xFFFF
#define LCD_COLOR_RED      0xF800
#define LCD_COLOR_GREEN    0x07E0
#define LCD_COLOR_BLUE     0x001F
#define LCD_COLOR_YELLOW   0xFFE0
#define LCD_COLOR_CYAN     0x07FF
#define LCD_COLOR_MAGENTA  0xF81F
#define LCD_COLOR_GRAY     0x8410
#define LCD_COLOR_DARKBLUE 0x0010
#define LCD_COLOR_ORANGE   0xFC00

/* 背光：PD12 低电平亮 */
#define LCD_BL_PORT  GPIOD
#define LCD_BL_PIN   GPIO_Pin_12
#define LCD_BL_ON()  GPIO_ResetBits(LCD_BL_PORT, LCD_BL_PIN)  /* 拉低=亮 */
#define LCD_BL_OFF() GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN)    /* 拉高=灭 */

/* 复位：PE1 */
#define LCD_RST_PORT GPIOE
#define LCD_RST_PIN  GPIO_Pin_1
#define LCD_RST_LOW()  GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_RST_HIGH() GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN)

/* 基础接口 */
void LCD_Init(void);
void LCD_Clear(uint16_t color);
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);

/* 字符接口：scale=放大倍数(1 或 2)，5x7 点阵 */
void LCD_ShowChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint8_t scale);
void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint8_t scale);
void LCD_ShowNum(uint16_t x, uint16_t y, uint8_t num, uint16_t color, uint8_t scale);

/* 卡片式仪表盘：一次画好整屏 UI */
void LCD_DrawDashboard(void);

/* 仪表盘数值刷新（只重绘数字区域，避免整屏闪烁） */
void LCD_UpdateHumidity(uint8_t humi);
void LCD_UpdateTemp(uint8_t temp);
void LCD_UpdateTouch(uint16_t x, uint16_t y);
void LCD_UpdateSteps(uint16_t steps);       /* 刷新步数（灰条右侧 4 位） */
void LCD_UpdateButtons(uint8_t led_on, uint8_t beep_on);

#endif /* __BSP_LCD_H */
