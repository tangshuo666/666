#ifndef __BSP_TOUCH_H
#define __BSP_TOUCH_H

#include "stm32f10x.h"

/*===========================================================
 * XPT2046 电阻触摸屏驱动（软件模拟 SPI）
 *
 * 接线：
 *   DCLK  -> PE0    时钟
 *   DIN   -> PE2    主机输出（MOSI，到芯片 DIN）
 *   DOUT  -> PE4    主机输入（MISO，来自芯片 DOUT）
 *   CS    -> PD13   片选（低有效）
 *   PENIRQ-> PE3    中断/触摸检测（低表示被按下）
 *
 * 方向匹配：屏幕是逆时针 90°（MADCTL=0x28），触摸原始数据要交换 XY。
 *   改屏幕方向时必须同步改 TOUCH_SWAP_XY，否则触摸位置对不上。
 *===========================================================*/

/* 方向开关：1 = 交换 X/Y（配合逆时针90°屏幕） */
#define TOUCH_SWAP_XY   1

/* XPT2046 控制字命令 */
#define TOUCH_CMD_X     0xD0    /* 读 X 坐标，12 位精度，差分参考 */
#define TOUCH_CMD_Y     0x90    /* 读 Y 坐标，12 位精度，差分参考 */
#define TOUCH_CMD_Z     0xB0    /* 读 Z（压力），可选 */

/* 触摸按键区域（横屏 320x240，与 bsp_lcd.c 的 Dashboard 一致） */
#define TOUCH_BTN_L_X0   10
#define TOUCH_BTN_L_X1   150
#define TOUCH_BTN_R_X0   170
#define TOUCH_BTN_R_X1   310
#define TOUCH_BTN_Y0     175
#define TOUCH_BTN_Y1     225

/* 是否按下（PENIRQ 为低表示按下） */
#define TOUCH_PRESSED()  (GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_3) == 0)

/* 按键返回值 */
#define TOUCH_KEY_NONE   0
#define TOUCH_KEY_LED    1
#define TOUCH_KEY_BEEP   2

void TOUCH_Init(void);
uint8_t TOUCH_ReadXY(uint16_t *x, uint16_t *y);   /* 返回 1=读到按下坐标，0=未按下 */
uint8_t TOUCH_GetKey(uint16_t x, uint16_t y);     /* 根据坐标判断落在哪个按键 */

#endif /* __BSP_TOUCH_H */
