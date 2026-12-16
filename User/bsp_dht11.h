#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/*===========================================================
 * DHT11 温湿度传感器（奥松电子，单总线）
 * 接线：OUT(DATA) -> PE6，VCC -> 3.3V/5V，GND -> GND
 * 用户实测：传感器 OUT 口接开发板 PE6
 *===========================================================*/
#define DHT11_GPIO_CLK    RCC_APB2Periph_GPIOE
#define DHT11_GPIO_PORT   GPIOE
#define DHT11_GPIO_PIN    GPIO_Pin_6

/* 初始化数据脚 */
void DHT11_Init(void);

/* 读取温湿度：*temp=整数摄氏度, *humi=整数百分比湿度
 * 返回 0 成功，1 失败（无响应或校验错误） */
uint8_t DHT11_ReadData(uint8_t *temp, uint8_t *humi);

#endif /* __BSP_DHT11_H */
