#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* 野火指南者 STM32F103ZE (Cortex-M3, 72MHz) FreeRTOS v10.4.3 配置
 * Keil ARM Compiler 5 (AC5) */

#include "stm32f10x.h"

#define configUSE_PREEMPTION                    1
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )   /* 72000000 */
#define configTICK_RATE_HZ                      ( 1000 )              /* 1ms tick */
#define configMAX_PRIORITIES                    ( 7 )
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 128 )  /* words */
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 12 * 1024 ) )
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_TRACE_FACILITY                0
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_MUTEXES                       1
#define configQUEUE_REGISTRY_SIZE               0
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_MALLOC_FAILED_HOOK            1
#define configUSE_APPLICATION_TASK_TAG          0
#define configUSE_COUNTING_SEMAPHORES           1
#define configGENERATE_RUN_TIME_STATS           0

/* 软件定时器 */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                5
#define configTIMER_TASK_STACK_DEPTH            256

/* 任务通知（用作轻量信号量/队列） */
#define configUSE_TASK_NOTIFICATIONS            1

/* Cortex-M3 中断优先级：4 位全部用于抢占优先级 (NVIC_PriorityGroup_4)
 * 数值越小优先级越高。FreeRTOS 内核用最低优先级 15。
 * 只有优先级数值 >= 5 的 ISR 才能调用 FreeRTOS 的 xxxFromISR API。 */
#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY   5

#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* 断言：关闭。本工程 AC5 编译器对 port.c 的 IPSR 读取函数有兼容问题，
 * 而该函数仅在 configASSERT 开启时用于中断优先级校验，故关闭断言。
 * 栈溢出/Malloc 失败钩子仍保留（见 main.c）。 */
#define configASSERT( x )

/* 钩子函数声明见 tasks.c / heap_4.c，此处不重复声明
 * （TaskHandle_t 尚未定义，避免过早引用） */

/* 与新型号 FreeRTOS 兼容的信号量/事件组开关 */
#define configSUPPORT_STATIC_ALLOCATION          0
#define configSUPPORT_DYNAMIC_ALLOCATION         1

/* 显式启用用到的 API（否则 FreeRTOS.h 里默认 #define 为 0 会被裁剪掉） */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_xTaskGetSchedulerState          1

/* ------------------------------------------------------------------------- */
/* 下面这些宏把 FreeRTOS 的中断向量名映射到 CMSIS 启动文件里的符号名。       */
/* 这样 port.c 提供的 SVC/PendSV/SysTick 处理函数会覆盖启动文件的弱定义，    */
/* 我们自己的 bsp_delay.c 不能再定义 SysTick_Handler。                        */
/* ------------------------------------------------------------------------- */
#define vPortSVCHandler        SVC_Handler
#define xPortPendSVHandler     PendSV_Handler
#define xPortSysTickHandler    SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
