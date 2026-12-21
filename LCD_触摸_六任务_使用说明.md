# 六任务 + LCD 仪表盘 + 触摸 —— 烧录与使用说明

生成日期：2026-12-21
工程：`C:\Users\唐硕\Desktop\Demo_Code`
固件：`C:\Users\唐硕\Desktop\Demo_Code\Output\iSO-STM32.hex`（59030 字节，0 错误编译）

## 一、这次新增了什么

在原来的 4 任务（命令/LED/蜂鸣器/DHT11）基础上，补齐到 **6 个 FreeRTOS 任务**：

| 任务 | 优先级 | 功能 |
|---|---|---|
| Task_CTRL | 4 | 命令队列统一执行 LED/蜂鸣器动作 |
| Task_UART | 3 | 串口收命令 1/2/3/4/0 |
| Task_KEY | 3 | 扫描 K1/K2 |
| Task_LED | 2 | 500ms 自动红绿蓝 / 常亮 / 常灭 |
| Task_DHT | 2 | 每 2 秒读温湿度(PE6)，串口上报 + 存共享变量 |
| Task_LCD | 2 | 卡片式仪表盘 + 触摸坐标 + 两个触摸按键 |

新增硬件驱动：
- `bsp_fsmc.c/h` —— FSMC 16 位并口（NE1）
- `bsp_lcd.c/h` —— ILI9341 屏幕，逆时针 90°（横屏 320×240）
- `bsp_lcd_font.h` —— 5×7 点阵字库
- `bsp_touch.c/h` —— XPT2046 电阻触摸（软件模拟 SPI）
- `App/app_mode.h` —— 应用模式开关

## 二、接线确认（烧录前核对）

| 模块 | 引脚 |
|---|---|
| DHT11 | OUT → PE6，3.3V，4.7kΩ 上拉 |
| LCD 屏 | FSMC NE1：RS=PD11、RST=PE1、BL=PD12（低电平亮），数据线 D0~D15 |
| 触摸 | DCLK=PE0、DIN=PE2、DOUT=PE4、CS=PD13、PENIRQ=PE3 |
| 蜂鸣器 | PA8（无源，方波驱动） |
| RGB 灯 | PB5/PB0/PB1（低电平亮，共阳） |
| 串口 | PA9 TX / PA10 RX，115200 8N1 |

## 三、烧录

```
cd C:\Users\唐硕\Desktop\Demo_Code
python stm32_isp_flash.py --port COM3 --flash --hex "C:\Users\唐硕\Desktop\Demo_Code\Output\iSO-STM32.hex"
```
（COM 口按设备管理器实际显示的改，如 COM4）

## 四、烧录后验证清单

1. **屏幕**：上电后应显示卡片式仪表盘——蓝色背景、顶部青色标题栏 `STM32 WEATHER`、白色湿度/温度卡片、灰色触摸坐标条、底部红色 `LED` / `BEEP` 两个按键。
2. **串口**（115200）：每 2 秒打印一行 `HUM:xx%RH TEMP:xxC`，且屏幕数字同步刷新。
3. **方向**：屏幕应为逆时针 90°（横屏）。若方向不对，见第六节调整。
4. **串口命令**：`1`=全亮 `2`=全灭 `3`=响 `4`=停 `0`=全停 `5`=恢复自动闪烁。
5. **实体按键**：K1 翻转灯、K2 翻转蜂鸣器。
6. **触摸**：点屏幕左下 `LED` 键翻转灯、右下 `BEEP` 键翻转蜂鸣器；点任意位置灰色条显示 `TP:x,y` 坐标。

## 五、关键坑（已处理，改动时注意）

- FSMC 地址偏移是 `1<<17`（0x60020000），16 位总线 A16 对应 HADDR[17]；写错白屏。
- PD11 必须配复用推挽，漏配白屏。
- 工程必须含 `stm32f10x_fsmc.c`（本次已加），否则链接报 L6218E、hex 不更新。
- 背光 PD12 **低电平亮**，写反会"亮一下就灭"。
- 改屏幕方向必须同步改 `bsp_lcd.c` 的 MADCTL 和 `bsp_touch.h` 的 `TOUCH_SWAP_XY`。
- FreeRTOS 接管 SysTick，`bsp_delay.c` 用 DWT/软件循环，不冲突。
- **注意**：`.gitignore` 里有 `*.uvprojx`，Keil 工程文件默认不进 git，需要 `git add -f` 强制添加。

## 六、烧录后如发现问题

- **屏幕白屏** → 检查 FSMC 接线、PD11 复用推挽、`stm32f10x_fsmc.c` 是否在工程里。
- **屏幕全黑/不亮** → 检查背光 PD12（低电平亮），`LCD_BL_ON()` 是否被调用。
- **触摸坐标对不上/镜像** → 改 `bsp_touch.c` 里 `TOUCH_ReadXY()` 的 `(4096 - raw)` 与 `raw` 互换；或切换 `bsp_touch.h` 的 `TOUCH_SWAP_XY`。
- **屏幕方向错** → 改 `bsp_lcd.c` 的 `LCD_WR_DATA(0x28)`：`0x08`=竖屏0°、`0x28`=逆时针90°、`0xE8`=顺时针90°、`0xC8`=180°，并同步触摸方向。
- **触摸按键不响应** → 核对 `bsp_touch.h` 里 `TOUCH_BTN_*` 区域坐标与屏幕显示位置是否一致。

## 七、重新编译（改代码后）

UV4 命令行需管理员权限；也可直接用 ARMCC 逐个编译 + 链接。本次验证命令见工作记录。`build_log.txt` 记录了本次完整编译结果（0 错误）。
