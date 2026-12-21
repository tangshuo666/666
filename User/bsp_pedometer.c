#include "bsp_pedometer.h"

/*===========================================================
 * 计步器框架实现
 *
 * 步数存在 s_steps 里，最大 9999（屏幕 4 位显示）。
 * uint16_t 单变量读写在 ARM 上是原子的，加 volatile 防止
 * 被编译器优化掉（DHT 任务和 LCD 任务都要读它）。
 *===========================================================*/
static volatile uint16_t s_steps = 0;

void Pedo_Init(void)
{
    s_steps = 0;
}

void Pedo_AddStep(void)
{
    if (s_steps < 9999)
    {
        s_steps++;
    }
}

void Pedo_Reset(void)
{
    s_steps = 0;
}

uint16_t Pedo_Get(void)
{
    return s_steps;
}

/*===========================================================
 * 【预留接口】传感器轮询
 *
 * 现在没有加速度传感器，所以什么都不做。
 *
 * 将来接入 MPU6050 / ADXL345 时，在这里做三件事：
 *   1. 读三轴加速度 ax/ay/az
 *   2. 算合加速度，检测"波峰"（人走一步会产生一次峰值）
 *   3. 检测到一步就调用 Pedo_AddStep()
 *
 * 需要在 main.c 里加一个 Task_PEDO 任务周期性调用 Pedo_Poll()。
 * 框架其余部分（存储/显示/上报）都不用改。
 *===========================================================*/
void Pedo_Poll(void)
{
    /* 预留：接传感器后在此填峰值检测算法 */
}
