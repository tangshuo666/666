"""
Windows 蜂鸣器提示音：响 3 声，两短一长（短 - 短 - 长）

运行方式：
    python buzzer_beep.py
"""

import time
import winsound

# ===== 可调参数 =====
FREQUENCY = 880   # 音调频率，单位 Hz（推荐 600~1200）
SHORT_MS = 200    # 短音时长，单位毫秒
LONG_MS = 600     # 长音时长，单位毫秒
GAP_MS = 200      # 每声之间的间隔，单位毫秒
# ====================

for duration in (SHORT_MS, SHORT_MS, LONG_MS):
    winsound.Beep(FREQUENCY, duration)   # 阻塞式发声，发声结束后才返回
    time.sleep(GAP_MS / 1000)            # 停顿，让三声之间有间隔
