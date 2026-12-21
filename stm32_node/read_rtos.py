#!/usr/bin/env python3
import re
import struct
import subprocess
import sys

ELF_PATH  = "build/firmware.elf"
NUM_WORDS = 46

TASK_NAMES = [
    "T0_Idle_PwrSave (Prio 0)",
    "T1_SHT31        (Prio 3)",
    "T2_SGP40        (Prio 3)",
    "T3_BME680       (Prio 3)",
    "T4_BH1750       (Prio 3)",
    "T5_ZH03B        (Prio 4)",
    "T6_SenseAir     (Prio 4)",
    "T7_Packager     (Prio 3)",
    "T8_Monitor      (Prio 5)",
    "T9_Gateway      (Prio 5)",
    "T10_LCD_TFT     (Prio 2)",
]

def get_symbol_addr(symbol: str) -> int:
    out = subprocess.check_output(["arm-none-eabi-nm", ELF_PATH], text=True)
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[2] == symbol:
            return int(parts[0], 16)
    raise RuntimeError(f"Symbol {symbol} not found")

def read_words_openocd(addr: int, count: int):
    cmd = [
        "openocd",
        "-f", "interface/stlink.cfg",
        "-c", "set CPUTAPID 0x2ba01477",
        "-f", "target/stm32f1x.cfg",
        "-c", "init",
        "-c", "halt",
        "-c", f"mdw 0x{addr:08x} {count}",
        "-c", "resume",
        "-c", "exit",
    ]
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    words = []
    for line in proc.stdout.splitlines():
        m = re.match(r"^0x[0-9a-fA-F]{8}:\s+([0-9a-fA-F\s]+)$", line.strip())
        if m:
            for token in m.group(1).split():
                words.append(int(token, 16))
    if len(words) < count:
        print(proc.stdout)
        sys.exit(1)
    return words[:count]

def to_i32(u: int) -> int:
    return struct.unpack("<i", struct.pack("<I", u))[0]

def main():
    addr = get_symbol_addr("g_diag")
    w = read_words_openocd(addr, NUM_WORDS)

    uptime, node_id, ctx_sw, wfi_cnt, sys_fl, wdg_kicks = w[0:6]
    mask, alarm_m, i2c_cnt = w[6:9]
    addr_bytes = struct.pack("<4I", w[9], w[10], w[11], w[12])
    found = [f"0x{b:02X}" for b in addr_bytes[:min(i2c_cnt, 16)]]

    sht_t  = to_i32(w[13]) / 100.0
    sht_rh = w[14] / 100.0
    sgp    = w[15]
    bme_id = w[16]
    bme_t  = to_i32(w[17]) / 100.0
    bme_p  = w[18] / 100.0
    bme_h  = w[19] / 100.0
    bme_g  = w[20]
    lux    = w[21]
    pm1, pm25, pm10, zh_ok = w[22:26]
    co2, s8_ok = w[26:28]
    packed, gw_tx, gw_ack, ping_tx, pong_rx, rtt, gw_on = w[28:35]
    runs = w[35:46]

    st = lambda bit: "ONLINE " if (mask & (1 << bit)) else "OFFLINE"

    print("=" * 72)
    print(f" STM32F103 PREEMPTIVE RTOS NODE-{node_id} | Uptime: {uptime/1000:.2f}s | I2C({i2c_cnt}): {', '.join(found) or 'NONE'}")
    print(f" Context Switches: {ctx_sw} | Idle __WFI() Saves: {wfi_cnt} | IWDG Kicks: {wdg_kicks} | Flags: 0x{sys_fl:02X}")
    print("-" * 72)
    print(f" [SHT31 ] ({st(0)}) Temp = {sht_t:6.2f} C   | RH = {sht_rh:6.2f} %")
    print(f" [SGP40 ] ({st(1)}) SRAW_VOC = {sgp}")
    print(f" [BME680] ({st(2)}) ID=0x{bme_id:02X} | T={bme_t:5.2f}C | P={bme_p:7.2f}hPa | RH={bme_h:5.2f}% | Gas={bme_g} Ohm")
    print(f" [BH1750] ({st(3)}) Light = {lux} lux")
    print(f" [ZH03B ] ({st(4)}) PM1.0={pm1} | PM2.5={pm25} | PM10={pm10} ug/m3 (pkts={zh_ok})")
    print(f" [S8 CO2] ({st(5)}) CO2 = {co2} ppm (pkts={s8_ok})")
    print("-" * 72)
    print(f" [PACKAGER & GATEWAY] Packed={packed} | DATA_TX={gw_tx} (ACK={gw_ack}) | PING_TX={ping_tx} PONG_RX={pong_rx} (RTT={rtt}ms, GW={'ONLINE' if gw_on else 'WAIT'})")
    print("-" * 72)
    print(" [RTOS SCHEDULER - 11 THREADS DISPATCH COUNTS]")
    for i in range(0, 11, 2):
        left = f"  {TASK_NAMES[i]}: {runs[i]:6d}"
        right = f"   |  {TASK_NAMES[i+1]}: {runs[i+1]:6d}" if (i + 1) < 11 else ""
        print(left + right)
    print("=" * 72)

if __name__ == "__main__":
    main()
