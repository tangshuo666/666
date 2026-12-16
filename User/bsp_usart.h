#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/* 野火指南者板载 CH340 USB 转串口接 USART1：
 *   PA9  = USART1_TX
 *   PA10 = USART1_RX
 * 波特率 115200, 8 数据位, 1 停止位, 无校验。
 */
#define DEBUG_USARTx          USART1
#define DEBUG_USART_CLK       RCC_APB2Periph_USART1
#define DEBUG_USART_GPIO_CLK  RCC_APB2Periph_GPIOA
#define DEBUG_USART_TX_PORT   GPIOA
#define DEBUG_USART_TX_PIN    GPIO_Pin_9
#define DEBUG_USART_RX_PORT   GPIOA
#define DEBUG_USART_RX_PIN    GPIO_Pin_10

void USART1_DebugInit(void);
void USART1_SendByte(uint8_t byte);
void USART1_SendString(const char *str);
/* 取走一个接收到的命令字符：无命令返回 0，有则返回该字符并清空 */
uint8_t USART1_GetCmd(void);

#endif /* __BSP_USART_H */
