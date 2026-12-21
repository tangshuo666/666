#ifndef __APP_MODE_H
#define __APP_MODE_H

/*===========================================================
 * 应用模式开关
 * 当前工程：FreeRTOS 多任务模式（6 个任务）
 * 不用 TIM1~TIM8，SysTick 交给 FreeRTOS 内核管理。
 *===========================================================*/
#define APP_MODE_FREERTOS    1

/* SysTick 由 FreeRTOS 接管后，老版 bsp_systick.c 里同名的
 * SysTick_Handler 需要用这个宏屏蔽，否则重复定义链接报错。
 * 本工程 bsp_delay.c 已改为 DWT/软件延时，不依赖 SysTick。 */
#define APP_USE_FREERTOS     1

#endif /* __APP_MODE_H */
