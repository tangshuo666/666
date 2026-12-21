#ifndef __BSP_PEDOMETER_H
#define __BSP_PEDOMETER_H

#include "stm32f10x.h"

/*===========================================================
 * 计步器框架（bsp_pedometer）
 *
 * 当前状态：只有"步数存储 + 显示 + 上报"的框架，
 *           还没有接加速度传感器，Pedo_Poll() 是空函数。
 *
 * 怎么测试（现阶段）：
 *   串口发 '6' = 步数 +1，发 '7' = 步数清零。
 *   屏幕灰条右侧显示 STEP:xxxx，串口每 2 秒随温湿度一起上报。
 *
 * 将来接真传感器（如 MPU6050 / ADXL345）：
 *   只需在 bsp_pedometer.c 的 Pedo_Poll() 里填三轴读数 + 峰值检测，
 *   检测到一步就调用 Pedo_AddStep()，其它代码一个字都不用改。
 *===========================================================*/

/* 步数模块初始化（上电清 0） */
void Pedo_Init(void);

/* 步数 +1（传感器检测到一步时调用；内部上限 9999） */
void Pedo_AddStep(void);

/* 步数清零（串口命令 7） */
void Pedo_Reset(void);

/* 读当前步数 */
uint16_t Pedo_Get(void);

/* 轮询传感器：当前为空，预留给加速度计驱动 */
void Pedo_Poll(void);

#endif /* __BSP_PEDOMETER_H */
