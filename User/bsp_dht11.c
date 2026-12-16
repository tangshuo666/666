#include "bsp_dht11.h"
#include "bsp_delay.h"
#include "FreeRTOS.h"
#include "task.h"

/* 基于奥松 DHT11 说明书 5.3 节时序实现
 * SystemCoreClock=72MHz；用 DWT 周期计数器做精确 us 延时（独立于 SysTick）。
 * 引入 FreeRTOS 后 SysTick 归内核，绝不能在这里重配它。
 *
 * 关键时序（表7）：
 *   Tbe  主机起始拉低 18~30ms        -> 用 20ms
 *   Tgo  主机释放总线 10~35us        -> 用 30us
 *   Trel 响应低电平 78~88us
 *   Treh 响应高电平 80~92us
 *   TLOW 数据位低电平 50~58us
 *   TH0  数据"0"高电平 23~27us
 *   TH1  数据"1"高电平 68~74us
 *   判定：数据位拉低结束后延时 40us 再读电平，高=1，低=0
 */
#define DQ_OUT_0()  GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DQ_OUT_1()  GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DQ_IN()     GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/* 数据脚：开漏输出（说明书要求开漏/三态，外部或内部上拉） */
static void DQ_OutOD(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_GPIO_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_OD;   /* 开漏输出，释放时靠上拉拉高 */
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

/* 数据脚：上拉输入（读响应与数据） */
static void DQ_InPU(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin  = DHT11_GPIO_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    DWT_Delay_Init();          /* 使能 DWT 周期计数器 */
    DQ_OutOD();
    DQ_OUT_1();                /* 开漏输出高 = 释放总线，空闲为高 */
}

/* 等待 DATA 变为指定电平，带超时（us） */
static uint8_t dht_wait(uint8_t level, uint32_t timeout_us)
{
    while (DQ_IN() == level)
    {
        DWT_Delay_us(1);
        if (--timeout_us == 0) return 1;
    }
    return 0;
}

static uint8_t dht_read_byte(void)
{
    uint8_t i, dat = 0;
    for (i = 0; i < 8; i++)
    {
        if (dht_wait(0, 200)) break;       /* 等 50us 低电平结束 */
        DWT_Delay_us(40);                  /* 40us 后采样：>27us 为 1 */
        dat <<= 1;
        if (DQ_IN() == 1) dat |= 1;
        if (dht_wait(1, 200)) break;       /* 等本 bit 高电平结束 */
    }
    return dat;
}

/* 读取一次。返回 0 成功，1 失败 */
uint8_t DHT11_ReadData(uint8_t *temp, uint8_t *humi)
{
    uint8_t buf[5], i, fail = 0;

    /* 单总线时序严格，读取期间关全局中断（约 25ms）；不触碰 SysTick。
     * taskDISABLE_INTERRUPTS 在 FreeRTOS 下等价于关 BASEPRI/PRIMASK。 */
    taskDISABLE_INTERRUPTS();

    /* 主机发起始信号：拉低 20ms，再释放 30us */
    DQ_OutOD();
    DQ_OUT_0();
    DWT_Delay_us(20000);
    DQ_OUT_1();
    DWT_Delay_us(30);

    /* 切上拉输入，等从机响应：低 83us + 高 87us */
    DQ_InPU();
    if (dht_wait(1, 200)) fail = 1;             /* 等 DHT11 拉低 */
    if (!fail && dht_wait(0, 200)) fail = 1;    /* 等 DHT11 拉高（准备发数据） */

    if (!fail)
    {
        /* 读 5 字节：湿度整数/湿度小数/温度整数/温度小数/校验 */
        for (i = 0; i < 5; i++) buf[i] = dht_read_byte();
        /* 校验：前 4 字节和的低 8 位 = 第 5 字节 */
        if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
            fail = 1;
    }

    taskENABLE_INTERRUPTS();

    if (fail) return 1;
    *humi = buf[0];   /* 湿度整数 %RH */
    *temp = buf[2];   /* 温度整数 ℃ */
    return 0;
}
