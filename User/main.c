#include "stm32f10x.h"
#include "App/app_mode.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_rgb.h"
#include "bsp_delay.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"
#include "bsp_lcd.h"
#include "bsp_touch.h"
#include "bsp_pedometer.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*===========================================================
 * 野火指南者 —— FreeRTOS v10.4.3 六任务综合实验
 *
 * 任务划分（6 个应用任务 + IDLE）：
 *   Task_CTRL (4) : 命令队列统一执行 LED/蜂鸣器动作
 *   Task_UART (3) : 串口收命令 1/2/3/4/0
 *   Task_KEY  (3) : 扫描 K1/K2 按键
 *   Task_LED  (2) : 500ms 自动红绿蓝 / 常亮 / 常灭
 *   Task_DHT  (2) : 每 2s 读温湿度(PE6)，串口上报 + 存共享变量
 *   Task_LCD  (2) : 卡片式仪表盘 + 触摸坐标 + 两个触摸按键
 *
 * 串口命令：1=全亮  2=全灭  3=响  4=停  0=全停（5=恢复自动闪烁，附加）
 *           6=步数+1  7=步数清零（计步框架测试用，接真传感器后不用手按）
 * 按键：K1 翻转灯、K2 翻转蜂鸣器
 * 触摸：左键 LED 翻转灯、右键 BEEP 翻转蜂鸣器（与串口共用命令队列）
 * 计步：框架已就绪，传感器接口 Pedo_Poll() 预留空函数，接加速度计后填算法即可
 *===========================================================*/

/* ---------- 命令码 ---------- */
#define CMD_ALL_OFF      0    /* 全停 */
#define CMD_LED_ON       1    /* 全亮 */
#define CMD_LED_OFF      2    /* 全灭 */
#define CMD_BEEP_ON      3    /* 响 */
#define CMD_BEEP_OFF     4    /* 停 */
#define CMD_LED_TOGGLE   5    /* 翻转灯（K1 / 触摸左键） */
#define CMD_BEEP_TOGGLE  6    /* 翻转蜂鸣器（K2 / 触摸右键） */
#define CMD_LED_AUTO     7    /* 恢复自动闪烁（附加命令 5） */
#define CMD_STEP_ADD     8    /* 步数 +1（串口命令 6，测试用） */
#define CMD_STEP_RESET   9    /* 步数清零（串口命令 7） */

/* ---------- LED 模式 ---------- */
#define LED_MODE_AUTO    0
#define LED_MODE_ON      1
#define LED_MODE_OFF     2

#define BLINK_MS         500
#define DHT11_MS         2000
#define LCD_REFRESH_MS   200

/* ---------- 共享状态（uint8_t 读写在 ARM 上原子，加 volatile 防优化） ---------- */
static volatile uint8_t g_led_mode  = LED_MODE_AUTO;
static volatile uint8_t g_beep_on   = 0;
static volatile uint8_t g_humi      = 0;
static volatile uint8_t g_temp      = 0;
static volatile uint16_t g_tp_x     = 0;
static volatile uint16_t g_tp_y     = 0;

/* 命令队列句柄：所有输入源（串口/按键/触摸）都往这里发命令 */
static QueueHandle_t g_cmdQueue;

/* ---------- 工具：发命令到队列（非阻塞，满则丢弃） ---------- */
static void Cmd_Send(uint8_t cmd)
{
    xQueueSend(g_cmdQueue, &cmd, 0);
}

/* ---------- 工具：串口打印两位数字 ---------- */
static void Send2Digit(uint8_t n)
{
    USART1_SendByte('0' + (n / 10) % 10);
    USART1_SendByte('0' + (n % 10));
}

/* ---------- 工具：串口打印四位数字（步数用，0000~9999） ---------- */
static void Send4Digit(uint16_t n)
{
    USART1_SendByte('0' + (n / 1000) % 10);
    USART1_SendByte('0' + (n / 100)  % 10);
    USART1_SendByte('0' + (n / 10)   % 10);
    USART1_SendByte('0' + (n)        % 10);
}

/*===========================================================
 * Task_CTRL (4)：命令队列统一执行 LED/蜂鸣器动作
 * 只更新共享状态 + 驱动蜂鸣器方波；LED 硬件由 Task_LED 统一驱动，
 * 避免两个任务同时写 RGB 造成冲突。
 *===========================================================*/
static void vTaskCTRL(void *arg)
{
    uint8_t cmd;
    (void)arg;

    for (;;)
    {
        if (xQueueReceive(g_cmdQueue, &cmd, 0) == pdTRUE)
        {
            switch (cmd)
            {
                case CMD_ALL_OFF:
                    g_led_mode = LED_MODE_OFF;
                    g_beep_on  = 0;
                    break;

                case CMD_LED_ON:
                    g_led_mode = LED_MODE_ON;
                    break;

                case CMD_LED_OFF:
                    g_led_mode = LED_MODE_OFF;
                    break;

                case CMD_BEEP_ON:
                    g_beep_on = 1;
                    break;

                case CMD_BEEP_OFF:
                    g_beep_on = 0;
                    break;

                case CMD_LED_TOGGLE:
                    g_led_mode = (g_led_mode == LED_MODE_ON) ? LED_MODE_OFF : LED_MODE_ON;
                    break;

                case CMD_BEEP_TOGGLE:
                    g_beep_on = !g_beep_on;
                    break;

                case CMD_LED_AUTO:
                    g_led_mode = LED_MODE_AUTO;
                    break;

                case CMD_STEP_ADD:               /* 串口 6：步数 +1 */
                    Pedo_AddStep();
                    taskENTER_CRITICAL();
                    USART1_SendString("STEP:"); Send4Digit(Pedo_Get());
                    USART1_SendString("\r\n");
                    taskEXIT_CRITICAL();
                    break;

                case CMD_STEP_RESET:             /* 串口 7：步数清零 */
                    Pedo_Reset();
                    taskENTER_CRITICAL();
                    USART1_SendString("STEP:"); Send4Digit(Pedo_Get());
                    USART1_SendString(" (reset)\r\n");
                    taskEXIT_CRITICAL();
                    break;

                default:
                    break;
            }
        }

        /* 蜂鸣器：响的时候持续输出方波，每次翻转让出 CPU */
        if (g_beep_on)
        {
            BEEP_Tone();
            taskYIELD();
        }
        else
        {
            BEEP_OFF();
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }
}

/*===========================================================
 * Task_UART (3)：串口收发命令
 *===========================================================*/
static void vTaskUART(void *arg)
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
                case '1': Cmd_Send(CMD_LED_ON);   break;   /* 全亮 */
                case '2': Cmd_Send(CMD_LED_OFF);  break;   /* 全灭 */
                case '3': Cmd_Send(CMD_BEEP_ON);  break;   /* 响 */
                case '4': Cmd_Send(CMD_BEEP_OFF); break;   /* 停 */
                case '0': Cmd_Send(CMD_ALL_OFF);  break;   /* 全停 */
                case '5': Cmd_Send(CMD_LED_AUTO); break;   /* 恢复自动 */
                case '6': Cmd_Send(CMD_STEP_ADD);   break;  /* 步数 +1 */
                case '7': Cmd_Send(CMD_STEP_RESET); break;  /* 步数清零 */
                default: break;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/*===========================================================
 * Task_KEY (3)：扫描 K1/K2，翻转动作走命令队列
 *===========================================================*/
static void vTaskKEY(void *arg)
{
    (void)arg;

    for (;;)
    {
        if (KEY_TakeEvent(KEY1)) Cmd_Send(CMD_LED_TOGGLE);
        if (KEY_TakeEvent(KEY2)) Cmd_Send(CMD_BEEP_TOGGLE);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/*===========================================================
 * Task_LED (2)：500ms 自动红绿蓝 / 常亮 / 常灭
 *===========================================================*/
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
            RGB_SetColor(RGB_WHITE);          /* 全亮 = 红绿蓝全开 */
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        else  /* LED_MODE_OFF */
        {
            RGB_SetColor(0);                  /* 全灭 */
            vTaskDelay(pdMS_TO_TICKS(50));
        }
    }
}

/*===========================================================
 * Task_DHT11 (2)：每 2 秒读温湿度，串口上报 + 存共享变量
 *===========================================================*/
static void vTaskDHT(void *arg)
{
    uint8_t t = 0, h = 0;
    uint8_t ok;
    (void)arg;

    /* 上电等 2s 让传感器完成初始化，期间保持总线空闲 */
    vTaskDelay(pdMS_TO_TICKS(2100));

    for (;;)
    {
        /* 单次读取即可：本任务每 2s 循环一次，天然满足 DHT11 两次读取间隔 >=2s 的要求。
         * 之前背靠背连读两次、中间无延时，第二次传感器还没恢复必然失败，
         * 偶发两次都失败就上报 error，导致成功率偏低。 */
        ok = (DHT11_ReadData(&t, &h) == 0);

        if (ok)
        {
            g_temp = t;                       /* 存共享变量给 LCD 显示 */
            g_humi = h;

            taskENTER_CRITICAL();             /* 保护串口输出完整 */
            USART1_SendString("HUM:"); Send2Digit(h);
            USART1_SendString("%RH TEMP:"); Send2Digit(t);
            USART1_SendString("C\r\n");
            taskEXIT_CRITICAL();
        }
        else
        {
            taskENTER_CRITICAL();
            USART1_SendString("DHT11 error (check PE6 wiring)\r\n");
            taskEXIT_CRITICAL();
        }

        LCD_UpdateHumidity(g_humi);
        LCD_UpdateTemp(g_temp);

        vTaskDelay(pdMS_TO_TICKS(DHT11_MS));  /* 通信间隔 >=2s */
    }
}

/*===========================================================
 * Task_LCD (2)：卡片式仪表盘 + 触摸坐标 + 两个触摸按键
 *===========================================================*/
static void vTaskLCD(void *arg)
{
    uint16_t x, y;
    uint8_t key, last_key = TOUCH_KEY_NONE;
    uint16_t last_steps = 0xFFFF;             /* 上电强制刷新一次步数 */
    (void)arg;

    LCD_DrawDashboard();                      /* 上电画一次整屏 UI */
    LCD_UpdateHumidity(g_humi);
    LCD_UpdateTemp(g_temp);
    LCD_UpdateButtons(0, 0);

    for (;;)
    {
        if (TOUCH_ReadXY(&x, &y))
        {
            g_tp_x = x;                       /* 存共享变量 */
            g_tp_y = y;
            LCD_UpdateTouch(x, y);

            key = TOUCH_GetKey(x, y);
            /* 只在"新的按下"时触发一次，避免长按重复发命令 */
            if (key != TOUCH_KEY_NONE && key != last_key)
            {
                if (key == TOUCH_KEY_LED)  Cmd_Send(CMD_LED_TOGGLE);
                if (key == TOUCH_KEY_BEEP) Cmd_Send(CMD_BEEP_TOGGLE);
                LCD_UpdateButtons(g_led_mode == LED_MODE_ON, g_beep_on);
            }
            last_key = key;
        }
        else
        {
            last_key = TOUCH_KEY_NONE;        /* 松手后允许下次再按 */
        }

        /* 步数变化时才重绘，避免每次都刷 */
        if (Pedo_Get() != last_steps)
        {
            last_steps = Pedo_Get();
            LCD_UpdateSteps(last_steps);
        }

        vTaskDelay(pdMS_TO_TICKS(LCD_REFRESH_MS));
    }
}

/*===========================================================
 * FreeRTOS 钩子与断言
 *===========================================================*/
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

/*===========================================================
 * main
 *===========================================================*/
int main(void)
{
    /* 外设初始化（SysTick 不在这里配置，交给 FreeRTOS 调度器） */
    KEY_EXTI_Config();
    RGB_GPIO_Config();
    BEEP_GPIO_Config();
    USART1_DebugInit();
    DHT11_Init();
    Pedo_Init();                              /* 计步框架：步数清 0 */
    LCD_Init();                               /* FSMC + ILI9341，含背光 */
    TOUCH_Init();                             /* XPT2046 软件 SPI */

    USART1_SendString("\r\n=================================\r\n");
    USART1_SendString(" STM32 FreeRTOS v10.4.3 + LCD\r\n");
    USART1_SendString(" Baud=115200 8N1, 6 tasks running\r\n");
    USART1_SendString(" 1=LED ON  2=LED OFF  3=BEEP ON\r\n");
    USART1_SendString(" 4=BEEP OFF  0=ALL OFF  5=Auto blink\r\n");
    USART1_SendString(" K1/K2 toggle LED/BEEP; touch keys too\r\n");
    USART1_SendString(" DHT11 (PE6) report every 2s\r\n");
    USART1_SendString(" 6=STEP+1  7=STEP reset (pedometer frame)\r\n");
    USART1_SendString("=================================\r\n");

    /* 创建命令队列：深度 8，元素 1 字节 */
    g_cmdQueue = xQueueCreate(8, sizeof(uint8_t));

    /* 创建 6 个任务 */
    xTaskCreate(vTaskCTRL,  "CTRL",  128, NULL, 4, NULL);
    xTaskCreate(vTaskUART,  "UART",  128, NULL, 3, NULL);
    xTaskCreate(vTaskKEY,   "KEY",   128, NULL, 3, NULL);
    xTaskCreate(vTaskLED,   "LED",   128, NULL, 2, NULL);
    xTaskCreate(vTaskDHT,   "DHT",   192, NULL, 2, NULL);
    xTaskCreate(vTaskLCD,   "LCD",   256, NULL, 2, NULL);

    /* 启动调度器（此后 SysTick 由内核接管） */
    vTaskStartScheduler();

    /* 正常不会到这里；若堆不足导致调度器启动失败会停在这 */
    for (;;);
}
