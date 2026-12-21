#include "bsp_fsmc.h"

/*===========================================================
 * FSMC 初始化 —— 挂 ILI9341 到 Bank1 NORSRAM1 (NE1)
 *
 * GPIO 分配（只列 FSMC 复用脚，背光 PD12 / 触摸 CS PD13 不在此列）：
 *   D0~D3   : PD14 PD15 PD0  PD1
 *   D4~D12  : PE7 ~ PE15
 *   D13~D15 : PD8  PD9  PD10
 *   NOE(RD) : PD4     NWE(WR): PD5
 *   NE1(CS) : PD7     A16(RS): PD11   ← PD11 必须复用推挽，否则白屏
 *===========================================================*/
static void FSMC_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 打开时钟：FSMC 挂在 AHB，GPIO 在 APB2，复用功能时钟 AFIO 也要开 */
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD |
                           RCC_APB2Periph_GPIOE |
                           RCC_APB2Periph_AFIO, ENABLE);

    /*---- GPIOD：地址/数据/控制线（不含 PD12 背光、PD13 触摸 CS）----*/
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0  | GPIO_Pin_1  |   /* D2 D3 */
                                  GPIO_Pin_4  | GPIO_Pin_5  |   /* NOE NWE */
                                  GPIO_Pin_7  | GPIO_Pin_8  |   /* NE1 D13 */
                                  GPIO_Pin_9  | GPIO_Pin_10 |   /* D14 D15 */
                                  GPIO_Pin_11 | GPIO_Pin_14 |   /* A16 D0 */
                                  GPIO_Pin_15;                  /* D1 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;   /* 复用推挽：PD11 在这里 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /*---- GPIOE：D4~D12 ----*/
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  |
                                  GPIO_Pin_10 | GPIO_Pin_11 | GPIO_Pin_12 |
                                  GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
}

/*-----------------------------------------------------------
 * FSMC 时序：地址建立 0、数据建立 8 个 HCLK，模式 A
 * 屏幕是 8080 并口时序，SRAM 模式即可，读写共用一套时序
 *-----------------------------------------------------------*/
static void FSMC_Bank1_Config(void)
{
    FSMC_NORSRAMInitTypeDef  FSMC_InitStructure;
    FSMC_NORSRAMTimingInitTypeDef FSMC_Timing;

    FSMC_Timing.FSMC_AddressSetupTime      = 0x00;
    FSMC_Timing.FSMC_AddressHoldTime       = 0x00;
    FSMC_Timing.FSMC_DataSetupTime         = 0x08;
    FSMC_Timing.FSMC_BusTurnAroundDuration = 0x00;
    FSMC_Timing.FSMC_CLKDivision           = 0x00;
    FSMC_Timing.FSMC_DataLatency           = 0x00;
    FSMC_Timing.FSMC_AccessMode            = FSMC_AccessMode_A;

    FSMC_InitStructure.FSMC_Bank                 = FSMC_Bank1_NORSRAM1;
    FSMC_InitStructure.FSMC_DataAddressMux       = FSMC_DataAddressMux_Disable;
    FSMC_InitStructure.FSMC_MemoryType           = FSMC_MemoryType_SRAM;
    FSMC_InitStructure.FSMC_MemoryDataWidth      = FSMC_MemoryDataWidth_16b;
    FSMC_InitStructure.FSMC_BurstAccessMode      = FSMC_BurstAccessMode_Disable;
    FSMC_InitStructure.FSMC_AsynchronousWait     = FSMC_AsynchronousWait_Disable;
    FSMC_InitStructure.FSMC_WaitSignalPolarity   = FSMC_WaitSignalPolarity_Low;
    FSMC_InitStructure.FSMC_WrapMode             = FSMC_WrapMode_Disable;
    FSMC_InitStructure.FSMC_WaitSignalActive     = FSMC_WaitSignalActive_BeforeWaitState;
    FSMC_InitStructure.FSMC_WriteOperation       = FSMC_WriteOperation_Enable;
    FSMC_InitStructure.FSMC_WaitSignal           = FSMC_WaitSignal_Disable;
    FSMC_InitStructure.FSMC_ExtendedMode         = FSMC_ExtendedMode_Disable;
    FSMC_InitStructure.FSMC_WriteBurst           = FSMC_WriteBurst_Disable;
    FSMC_InitStructure.FSMC_ReadWriteTimingStruct = &FSMC_Timing;
    FSMC_InitStructure.FSMC_WriteTimingStruct     = &FSMC_Timing;

    FSMC_NORSRAMInit(&FSMC_InitStructure);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

void FSMC_LCD_Init(void)
{
    FSMC_GPIO_Config();
    FSMC_Bank1_Config();
}
