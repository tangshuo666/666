/*
 * Windows 蜂鸣器提示音：响 3 声，两短一长（短 - 短 - 长）
 *
 * 编译（MinGW-w64）：
 *     g++ -o buzzer_beep.exe buzzer_beep.cpp
 * 编译（MSVC，在 "Developer Command Prompt" 里）：
 *     cl /EHsc buzzer_beep.cpp
 * 运行：
 *     buzzer_beep.exe
 */

#include <windows.h>

int main()
{
    // ===== 可调参数 =====
    const DWORD frequency = 880;   // 音调频率，单位 Hz（推荐 600~1200）
    const DWORD shortMs   = 200;   // 短音时长，单位毫秒
    const DWORD longMs    = 600;   // 长音时长，单位毫秒
    const DWORD gapMs     = 200;   // 每声之间的间隔，单位毫秒
    // ====================

    // Beep 是阻塞式的，发声结束后才会返回；Sleep 用于留出声间间隔
    Beep(frequency, shortMs);   // 第一声：短
    Sleep(gapMs);

    Beep(frequency, shortMs);   // 第二声：短
    Sleep(gapMs);

    Beep(frequency, longMs);    // 第三声：长
    Sleep(gapMs);

    return 0;
}
