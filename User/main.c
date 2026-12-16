#include "stm32f10x.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"
#include "FreeRTOS.h"
#include "task.h"

/* 野火指南者 —— FreeRTOS v10.4.3 多任务演示（SysTick 由内核管理，无 TIM 定时器）
 *
 * 任务划分（4 个应用任务 + IDLE）：
 *   vTaskCmd   : 串口命令 '1'~'5' + K1/K2 按键，更新全局状态       (prio 4)
 *   vTaskLED   : 红绿灯每 500ms 交替闪烁 / 常亮 / 常灭             (prio 3)
 *   vTaskBeep  : 蜂鸣器 2kHz 方波响 / 停                           (prio 3)
 *   vTaskDHT11 : 每 2s 读温湿度(PE6) 并上报串口                    (prio 2)
 *
 * 串口命令：1=响  2=停  3=LED亮  4=LED灭  5=恢复自动闪烁
 * 按键：K1 切 LED 常亮/灭；K2 切蜂鸣器响/停
 */

#define LED_MODE_AUTO   0
#define LED_MODE_ON     1
#define LED_MODE_OFF    2

#define BLINK_MS        500
#define DHT11_MS        2000

/* 任务间共享状态（单字节 volatile，ARM 上读写原子） */
static volatile uint8_t g_led_mode = LED_MODE_AUTO;
static volatile uint8_t g_beep_on  = 0;

/* 任务句柄 */
static TaskHandle_t hCmd, hLED, hBeep, hDHT;

/* ---------- 工具 ---------- */
static void Send2Digit(uint8_t n)
{
    USART1_SendByte('0' + (n / 10) % 10);
    USART1_SendByte('0' + (n % 10));
}

static void ReportDHT11(void)
{
    uint8_t t = 0, h = 0;
    uint8_t i, ok = 0;

    for (i = 0; i < 2; i++)          /* 说明书建议连续读 2 次取最新 */
    {
        if (DHT11_ReadData(&t, &h) == 0) ok = 1;
    }

    taskENTER_CRITICAL();            /* 保护串口输出完整，不被其它任务打断 */
    if (ok)
    {
        USART1_SendString("Temp: "); Send2Digit(t);
        USART1_SendString(" C   Humi: "); Send2Digit(h);
        USART1_SendString(" %\r\n");
    }
    else
    {
        USART1_SendString("DHT11 error (check PE6 wiring)\r\n");
    }
    taskEXIT_CRITICAL();
}

/* ---------- 任务：命令处理 ---------- */
static void vTaskCmd(void *arg)
{
    uint8_t cmd;
    (void)arg;

    for (;;)
    {
        cmd = USART1_GetCmd();
        if (cmd)
        {
            switch (cmd)
            {
                case '1': g_beep_on = 1; break;
                case '2': g_beep_on = 0; BEEP_OFF(); break;
                case '3': g_led_mode = LED_MODE_ON;  break;
                case '4': g_led_mode = LED_MODE_OFF; break;
                case '5': g_led_mode = LED_MODE_AUTO; break;
                default: break;
            }
        }

        if (KEY_TakeEvent(KEY1))
        {
            g_led_mode = (g_led_mode == LED_MODE_ON) ? LED_MODE_OFF : LED_MODE_ON;
        }

        if (KEY_TakeEvent(KEY2))
        {
            g_beep_on = !g_beep_on;
            if (!g_beep_on) BEEP_OFF();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* ---------- 任务：LED 闪烁/常亮/常灭 ---------- */
static void vTaskLED(void *arg)
{
    uint8_t green = 0;
    (void)arg;

    for (;;)
    {
        if (g_led_mode == LED_MODE_AUTO)
        {
            green = !green;
            RGB_SetColor(green ? RGB_GREEN : RGB_RED);
            vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
        }
        else if (g_led_mode == LED_MODE_ON)
        {
            RGB_SetColor(RGB_WHITE);
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        else  /* LED_MODE_OFF */
        {
            RGB_SetColor(0);
            vTaskDelay(pdMS_TO_TICKS(50));
        }
    }
}

/* ---------- 任务：蜂鸣器方波 ---------- */
static void vTaskBeep(void *arg)
{
    (void)arg;

    for (;;)
    {
        if (g_beep_on)
        {
            /* 软件方波约 2kHz（BEEP_Tone 内 250us 半周期）。
             * 每次翻转后 taskYIELD 让出 CPU，保证其它任务仍能运行。 */
            BEEP_Tone();
            taskYIELD();
        }
        else
        {
            BEEP_OFF();
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }
}

/* ---------- 任务：DHT11 温湿度 ---------- */
static void vTaskDHT11(void *arg)
{
    (void)arg;

    /* 上电等 2s 让传感器完成初始化，期间保持总线空闲 */
    vTaskDelay(pdMS_TO_TICKS(2100));

    for (;;)
    {
        ReportDHT11();
        vTaskDelay(pdMS_TO_TICKS(DHT11_MS));   /* 通信间隔 >=2s */
    }
}

/* ---------- FreeRTOS 钩子与断言 ---------- */
void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;);
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask; (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;);
}

void vAssertCalled(const char *file, uint32_t line)
{
    (void)file; (void)line;
    taskDISABLE_INTERRUPTS();
    for (;;);
}

/* ---------- main ---------- */
int main(void)
{
    /* 外设初始化（SysTick 不在这里配置，交给 FreeRTOS 调度器） */
    KEY_EXTI_Config();
    RGB_GPIO_Config();
    BEEP_GPIO_Config();
    USART1_DebugInit();
    DHT11_Init();

    USART1_SendString("\r\n=================================\r\n");
    USART1_SendString(" STM32 FreeRTOS v10.4.3 Ready\r\n");
    USART1_SendString(" Baud=115200 8N1, 4 tasks running\r\n");
    USART1_SendString(" 1=Beep ON  2=Beep OFF\r\n");
    USART1_SendString(" 3=LED ON   4=LED OFF  5=Auto blink\r\n");
    USART1_SendString(" Red/Green blink every 500ms\r\n");
    USART1_SendString(" DHT11 temp/humi every 2s on PE6\r\n");
    USART1_SendString("=================================\r\n");

    /* 创建任务 */
    xTaskCreate(vTaskCmd,   "Cmd",   128, NULL, 4, &hCmd);
    xTaskCreate(vTaskLED,   "LED",   128, NULL, 3, &hLED);
    xTaskCreate(vTaskBeep,  "Beep",  128, NULL, 3, &hBeep);
    xTaskCreate(vTaskDHT11, "DHT",   192, NULL, 2, &hDHT);

    /* 启动调度器（此后 SysTick 由内核接管） */
    vTaskStartScheduler();

    /* 正常不会到这里；若堆不足导致调度器启动失败会停在这 */
    for (;;);
}
