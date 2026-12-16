; FreeRTOS Cortex-M3 port —— 汇编层
; 由于本工程 ARMCC 5.05 无法编译 C 文件中的 __asm 裸函数（编译器内部崩溃），
; 将 vPortSVCHandler / prvStartFirstTask / xPortPendSVHandler 三个上下文切换
; 函数改为独立汇编文件实现，功能与 FreeRTOS 官方 port.c 完全一致。
; SystemCoreClock=72MHz, configMAX_SYSCALL_INTERRUPT_PRIORITY=5 -> 0x50

    PRESERVE8
    THUMB

    AREA    |.text|, CODE, READONLY

; extern pxCurrentTCB; extern vTaskSwitchContext
    IMPORT  pxCurrentTCB
    IMPORT  vTaskSwitchContext

;------------------------ 启动第一个任务 ------------------------
    EXPORT  prvStartFirstTask
prvStartFirstTask
    ldr r0, =0xE000ED08     ; VTOR
    ldr r0, [r0]
    ldr r0, [r0]            ; 初始 MSP
    msr msp, r0
    cpsie i
    cpsie f
    dsb
    isb
    svc 0
    nop
    nop

;------------------------ SVC 异常：恢复首个任务上下文 ------------------------
; 符号名 SVC_Handler 与启动文件向量表一致（FreeRTOSConfig.h 已将
; vPortSVCHandler 映射为 SVC_Handler），覆盖启动文件的弱定义。
    EXPORT  SVC_Handler
SVC_Handler
    ldr r3, =pxCurrentTCB
    ldr r1, [r3]
    ldr r0, [r1]            ; 任务栈顶
    ldmia r0!, {r4-r11}     ; 弹出 r4-r11
    msr psp, r0
    isb
    mov r0, #0
    msr basepri, r0
    orr r14, #0x0d          ; 返回线程模式使用 PSP
    bx r14

;------------------------ PendSV 异常：上/下文切换 ------------------------
; 符号名 PendSV_Handler 与启动文件向量表一致（config 已将
; xPortPendSVHandler 映射为 PendSV_Handler），覆盖启动文件弱定义。
    EXPORT  PendSV_Handler
PendSV_Handler
    mrs r0, psp
    isb
    ldr r3, =pxCurrentTCB
    ldr r2, [r3]

    stmdb r0!, {r4-r11}     ; 保存 r4-r11
    str r0, [r2]            ; 保存新栈顶到 TCB

    stmdb sp!, {r3, r14}
    mov r0, #0x50           ; configMAX_SYSCALL_INTERRUPT_PRIORITY(5)<<(8-4)
    msr basepri, r0
    dsb
    isb
    bl vTaskSwitchContext
    mov r0, #0
    msr basepri, r0
    ldmia sp!, {r3, r14}

    ldr r1, [r3]
    ldr r0, [r1]            ; 新任务栈顶
    ldmia r0!, {r4-r11}
    msr psp, r0
    isb
    bx r14
    nop

    ALIGN
    END
