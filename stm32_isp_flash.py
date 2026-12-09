#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
STM32F103 串口 ISP 一键烧录工具（野火指南者 / CH340 自动下载电路）
直接实现 STM32 系统 bootloader 协议（ST AN3155），无需 mcuisp 图形界面。

关键坑：STM32 bootloader 自动波特率检测对字节间隔敏感，必须逐字节发送！
一次性 write 多字节会粘包导致 NACK。

用法：
    python stm32_isp_flash.py --probe            # 只探测 bootloader
    python stm32_isp_flash.py --flash            # 探测 + 擦除 + 写入 + 校验 + 运行
    python stm32_isp_flash.py --port COM3 --flash
    python stm32_isp_flash.py --flash --no-verify
"""
import argparse
import sys
import time

import serial

DEFAULT_PORT = 'COM3'
DEFAULT_HEX = r'C:/Users/唐硕/Desktop/3-开发软件-更新/3-开发软件/串口下载软件/K1蜂鸣器_两短一长.hex'
BAUD = 115200
FLASH_BASE = 0x08000000
ACK, NACK = 0x79, 0x1F
BYTE_GAP = 0.012   # 字节间延时（秒），bootloader 自动波特率所需

# ---------- 基础通信（逐字节！） ----------

def send_bytes(ser, data, gap=BYTE_GAP):
    """逐字节发送，字节间留间隔，避免 bootloader 粘包"""
    for b in data:
        ser.write(bytes([b]))
        time.sleep(gap)


def read_byte(ser, timeout=3.0):
    end = time.time() + timeout
    while time.time() < end:
        b = ser.read(1)
        if b:
            return b[0]
    return None


def wait_ack(ser, timeout=3.0, label=''):
    b = read_byte(ser, timeout)
    tag = f' [{label}]' if label else ''
    if b == ACK:
        print(f'    ACK{tag}')
        return True
    if b == NACK:
        print(f'    NACK{tag}')
        return False
    print(f'    无响应(0x{b}){tag}' if b is not None else f'    超时{tag}')
    return False


def xor_check(data):
    c = 0
    for b in data:
        c ^= b
    return c


def addr_bytes(addr):
    return [(addr >> 24) & 0xFF, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF]


def send_cmd(ser, cmd):
    """命令帧：cmd + 补码，逐字节发送"""
    send_bytes(ser, [cmd, cmd ^ 0xFF])
    return wait_ack(ser, label=f'命令 0x{cmd:02X}')


def send_payload(ser, data, label='数据'):
    """数据帧：数据 + 校验字节（异或为 0），逐字节发送"""
    send_bytes(ser, list(data) + [xor_check(data)])
    return wait_ack(ser, label=label)


# ---------- 进入 bootloader ----------

def sync(ser, attempts=3):
    for _ in range(attempts):
        ser.reset_input_buffer()
        ser.write(b'\x7F')
        time.sleep(0.3)
        if ACK in ser.read(5):
            return True
        time.sleep(0.1)
    return False


def try_enter(ser):
    """遍历 DTR/RTS 组合，找到能稳定进入 bootloader 的方式"""
    for dtr in (True, False):
        for rts in (True, False):
            for reset_line in ('dtr', 'rts'):
                try:
                    ser.dtr = dtr
                    ser.rts = rts
                    time.sleep(0.3)
                    if reset_line == 'dtr':
                        ser.dtr = not dtr
                        time.sleep(0.2)
                        ser.dtr = dtr
                    else:
                        ser.rts = not rts
                        time.sleep(0.2)
                        ser.rts = rts
                    time.sleep(0.6)
                    if sync(ser):
                        print(f'  进入 bootloader: DTR={dtr}, RTS={rts}, 复位线={reset_line}')
                        return dtr, rts, reset_line
                except Exception as e:
                    pass
    return None


# ---------- Intel HEX 解析 ----------

def parse_hex(path):
    data = {}
    upper = 0
    seen_eof = False
    with open(path, 'r', encoding='ascii', errors='replace') as f:
        for lineno, line in enumerate(f, 1):
            line = line.strip()
            if not line:
                continue
            if not line.startswith(':'):
                raise ValueError(f'第 {lineno} 行不是有效 HEX 记录')
            raw = bytes.fromhex(line[1:])
            if len(raw) < 5:
                raise ValueError(f'第 {lineno} 行过短')
            length = raw[0]
            addr = (raw[1] << 8) | raw[2]
            rtype = raw[3]
            payload = raw[4:4 + length]
            got_checksum = raw[4 + length]
            if (sum(raw[:4 + length]) + got_checksum) & 0xFF != 0:
                raise ValueError(f'第 {lineno} 行校验和错误')
            if rtype == 0x00:
                for i, b in enumerate(payload):
                    data[upper + addr + i] = b
            elif rtype == 0x04:
                upper = ((payload[0] << 8) | payload[1]) << 16
            elif rtype == 0x01:
                seen_eof = True
                break
    if not data:
        raise ValueError('HEX 文件没有数据记录')
    return data


def make_blocks(data, block_size=256):
    if not data:
        return []
    lo, hi = min(data), max(data)
    start = (lo // block_size) * block_size
    end = ((hi // block_size) + 1) * block_size
    return [(a, bytes(data.get(x, 0xFF) for x in range(a, a + block_size)))
            for a in range(start, end, block_size)]


# ---------- 烧录流程 ----------

def get_info(ser):
    print('[*] 读取 bootloader 信息 ...')
    if not send_cmd(ser, 0x00):
        return False
    n = read_byte(ser, 3.0)
    if n is None:
        return False
    payload = b''
    while len(payload) < n:
        b = ser.read(n - len(payload))
        if not b:
            break
        payload += b
    final_ack = read_byte(ser, 3.0)
    version = payload[1] if len(payload) > 1 else 0
    cmds = [c for c in payload[2:] if c != ACK]
    print(f'  版本 0x{version:02X}, 支持命令: {" ".join(f"0x{c:02X}" for c in cmds)}')
    print(f'  GET 响应 ACK={final_ack == ACK}')
    return True


def erase_all(ser):
    print('[*] 全片擦除 ...')
    if not send_cmd(ser, 0x43):
        return False
    send_bytes(ser, [0xFF, 0x00])   # 全擦：0xff + 0x00
    if not wait_ack(ser, timeout=10.0, label='擦除命令'):
        return False
    if not wait_ack(ser, timeout=20.0, label='擦除完成'):
        return False
    print('  擦除完成')
    return True


def resync(ser):
    """重新复位进入 bootloader（0x7F 只在复位后第一时间有效）"""
    ser.dtr = True
    ser.rts = True
    time.sleep(0.5)
    ser.dtr = False
    time.sleep(0.2)
    ser.dtr = True
    time.sleep(0.8)
    return sync(ser)


def write_blocks(ser, blocks):
    print(f'[*] 写入 {len(blocks)} 个数据块 ...')
    if not resync(ser):
        print('  复位重新同步失败')
        return False
    print('  已复位重新同步')
    for i, (addr, chunk) in enumerate(blocks, 1):
        if not send_cmd(ser, 0x31):   # WRITE_MEMORY = 0x31（非 0x40！）
            return False
        # 地址 4 字节 + 地址校验（异或）
        if not send_payload(ser, addr_bytes(addr), f'地址 0x{addr:08X}'):
            return False
        # count = 字节数-1，然后 data，最后 checksum（含 count 和数据）
        count = len(chunk) - 1
        frame = bytes([count]) + chunk
        checksum = xor_check(frame)
        send_bytes(ser, list(frame) + [checksum])
        if not wait_ack(ser, label=f'数据 {len(chunk)}B'):
            return False
        print(f'  已写 {i}/{len(blocks)} @ 0x{addr:08X}')
    return True


def verify(ser, blocks):
    print('[*] 校验 Flash ...')
    for addr, chunk in blocks:
        if not send_cmd(ser, 0x11):
            return False
        if not send_payload(ser, addr_bytes(addr), '读取地址'):
            return False
        # 读取请求：count(0~254) + count取反，count+1 = 要读的字节数
        count = len(chunk) - 1
        send_bytes(ser, [count, count ^ 0xFF])
        if not wait_ack(ser, label='读取请求'):
            return False
        got = b''
        while len(got) < len(chunk):
            b = ser.read(len(chunk) - len(got))
            if not b:
                break
            got += b
        if got != chunk:
            diff = next((j for j in range(min(len(got), len(chunk))) if got[j] != chunk[j]), -1)
            print(f'  校验失败 @ 0x{addr:08X}，首个差异偏移 {diff} ({len(got)}/{len(chunk)} 字节)')
            return False
    print(f'  校验通过：{len(blocks)}/{len(blocks)} 块完全一致')
    return True


def jump_to_app(ser, dtr_boot):
    print('[*] 跳转到用户程序 ...')
    if send_cmd(ser, 0x21):
        send_payload(ser, addr_bytes(FLASH_BASE), '跳转地址')
    # 退出 bootloader：BOOT0=0，释放复位，让芯片从 Flash 重新启动
    # 指南者一键下载电路：DTR=True/RTS=True 进 bootloader；DTR=False/RTS=False 回正常运行
    try:
        ser.dtr = False
        ser.rts = False
        time.sleep(0.3)
    except Exception:
        pass
    print('  已切回正常启动模式 (BOOT0=0)')


def main():
    ap = argparse.ArgumentParser(description='STM32F103 串口 ISP 烧录')
    ap.add_argument('--port', default=DEFAULT_PORT)
    ap.add_argument('--hex', default=DEFAULT_HEX)
    ap.add_argument('--probe', action='store_true')
    ap.add_argument('--flash', action='store_true')
    ap.add_argument('--no-verify', action='store_true')
    args = ap.parse_args()

    if not args.probe and not args.flash:
        ap.print_help()
        return 1

    try:
        ser = serial.Serial(port=args.port, baudrate=BAUD, bytesize=8,
                            parity='N', stopbits=1, timeout=0.2,
                            rtscts=False, dsrdtr=False)
    except Exception as e:
        print(f'[错误] 打不开串口 {args.port}: {e}')
        return 1
    print(f'[+] 串口 {args.port} 已打开 @ {BAUD} bps')

    info = try_enter(ser)
    if info is None:
        print('[失败] 无法进入 bootloader，请确认 USB 线接下载口、驱动正常')
        ser.close()
        return 2
    dtr_boot, _, _ = info

    if not get_info(ser):
        print('[失败] bootloader 无响应')
        ser.close()
        return 2

    if args.probe:
        print('[探测成功] bootloader 可用，可执行 --flash')
        ser.close()
        return 0

    try:
        data = parse_hex(args.hex)
    except Exception as e:
        print(f'[错误] 解析 HEX 失败: {e}')
        ser.close()
        return 1
    lo, hi = min(data), max(data)
    print(f'[+] HEX: {len(data)} 字节, 0x{lo:08X}~0x{hi:08X}')
    blocks = make_blocks(data)
    print(f'[+] 切分为 {len(blocks)} 块')

    if not erase_all(ser):
        print('[失败] 擦除失败'); ser.close(); return 3
    if not write_blocks(ser, blocks):
        print('[失败] 写入失败'); ser.close(); return 4
    if not args.no_verify and not verify(ser, blocks):
        print('[失败] 校验失败'); ser.close(); return 5
    jump_to_app(ser, dtr_boot)
    ser.close()
    print('[完成] 烧录成功！当前固件功能请见源码 main.c 注释。')
    return 0


if __name__ == '__main__':
    sys.exit(main())
