#include "bsp_usart.h"
#include "bsp_delay.h"

/* 直接操作 USART 寄存器（CR1/SR/BR 位宏来自 stm32f10x.h），
 * 不依赖 stm32f10x_usart.c 库函数，无需把该库加入工程。 */

/* 115200bps @ 72MHz，USARTDIV=39.0625 -> BRR=0x271
 * 低 4 位小数 0x1 (1/16=0.0625)，高 12 位整数 0x27 (39) */
#define USART1_BRR_115200  0x271

/* 串口中断收到的命令字符（主循环取走） */
static volatile uint8_t s_rx_cmd = 0;

void USART1_DebugInit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(DEBUG_USART_GPIO_CLK | DEBUG_USART_CLK, ENABLE);

    /* PA9 TX：复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_TX_PORT, &GPIO_InitStructure);

    /* PA10 RX：浮空输入 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_RX_PORT, &GPIO_InitStructure);

    DEBUG_USARTx->BRR = USART1_BRR_115200;
    DEBUG_USARTx->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;

    /* PriorityGroup_4：4 位全作抢占优先级；数值 5 处于可管理范围 */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void USART1_SendByte(uint8_t byte)
{
    while (!(DEBUG_USARTx->SR & USART_SR_TXE));
    DEBUG_USARTx->DR = byte;
}

void USART1_SendString(const char *str)
{
    while (*str)
    {
        USART1_SendByte((uint8_t)*str++);
    }
}

/* 取走一个命令字符：读后清零，保证一次按键只响应一次 */
uint8_t USART1_GetCmd(void)
{
    uint8_t c = 0;
    if (s_rx_cmd)
    {
        c = s_rx_cmd;
        s_rx_cmd = 0;
    }
    return c;
}

/* USART1 接收中断：原样回显，并把收到的字符保存为命令 */
void USART1_IRQHandler(void)
{
    uint8_t data;

    if (DEBUG_USARTx->SR & USART_SR_RXNE)
    {
        data = (uint8_t)DEBUG_USARTx->DR;   /* 读 DR 清 RXNE */
        USART1_SendByte(data);              /* 回显给电脑 */
        s_rx_cmd = data;                    /* 交给主循环解析命令 */
    }
}
