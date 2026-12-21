#ifndef __BSP_FSMC_H
#define __BSP_FSMC_H

#include "stm32f10x.h"

/*===========================================================
 * FSMC 底层驱动 —— 驱动 ILI9341 液晶屏（野火指南者 F103VET6）
 *
 * 为什么用 FSMC？
 *   屏幕的 16 位并口直接挂到单片机的 FSMC 总线上，
 *   读写屏幕就像读写一个 SRAM 一样，用指针赋值即可，速度远快于软件模拟。
 *
 * 硬件连接（NE1 / Bank1）：
 *   FSMC_D0~D15  -> PD14 PD15 PD0 PD1 PE7~PE15 PD8 PD9 PD10
 *   FSMC_NOE(RD) -> PD4      FSMC_NWE(WR) -> PD5
 *   FSMC_NE1(CS) -> PD7      FSMC_A16(RS) -> PD11
 *   LCD_RST      -> PE1      LCD_BL(背光) -> PD12（低电平亮）
 *
 * 关键坑：
 *   1) 16 位总线时，FSMC 的 A16 对应 HADDR[17]，所以地址偏移是 (1<<17)，
 *      不是 (1<<16)。写错就会白屏。
 *   2) PD11 必须配置为复用推挽(AF_PP)，漏配同样白屏。
 *   3) PD12 是背光、PD13 是触摸 CS，不能配置成 FSMC 复用功能。
 *===========================================================*/

/* Bank1 NORSRAM1 起始地址：NE1 对应 0x60000000 */
#define FSMC_LCD_BASE     0x60000000UL

/* 16 位总线：A16 对应 HADDR[17]，命令/数据地址相差 (1<<17) */
#define LCD_CMD_ADDR   (*(volatile uint16_t *)(FSMC_LCD_BASE))
#define LCD_DATA_ADDR  (*(volatile uint16_t *)(FSMC_LCD_BASE + (1UL << 17)))

/* 对屏幕写命令 / 写数据（就是两个指针赋值，非常简单） */
#define LCD_WR_REG(reg)     (LCD_CMD_ADDR  = (uint16_t)(reg))
#define LCD_WR_DATA(dat)    (LCD_DATA_ADDR = (uint16_t)(dat))

void FSMC_LCD_Init(void);

#endif /* __BSP_FSMC_H */
