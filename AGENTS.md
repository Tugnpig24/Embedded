# AGENTS.md

Shared context for AI coding agents working in this repository.

## Project Overview
Bare-metal embedded firmware for an STM32F103 environmental sensor node running a custom preemptive RTOS kernel. It polls six sensors (4 over bit-banged I2C1, 2 over USART1/USART2), displays a 6-card dashboard on a 320x240 ILI9341 TFT via SPI1+DMA, communicates binary Modbus-CRC16 frames with an ESP32 gateway over USART3 (RS485 DE/RE), and supervises health with IWDG and heartbeat flags.

## Tech Stack
- **MCU:** STM32F103 (ARM Cortex-M3), 64 KB Flash @ `0x08000000`, 20 KB RAM @ `0x20000000` (`linker.ld`). Exact part number (e.g. C8T6): **UNVERIFIED** (not stated in code; `Makefile` passes OpenOCD `CPUTAPID 0x2ba01477`).
- **Clock:** HSI 8 MHz assumed (no PLL setup in code; `rtos/rtos_kernel.c` sets `SYST_RVR = 8000-1`; `mcal/usart_reg.c` BRR values assume 8 MHz; `mcal/spi_dma_reg.c` SPI1 at `fPCLK/2` = 4 MHz).
- **Toolchain:** `arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, `arm-none-eabi-size`, `arm-none-eabi-nm`, `openocd` (ST-Link), `python3` (`Makefile`, `read_rtos.py`).
- **Flags:** `-mcpu=cortex-m3 -mthumb -O1 -g3 -Wall -Wextra -ffreestanding -nostdlib -Irtos -Imcal -Idrivers` and `-T linker.ld -nostdlib -Wl,--gc-sections` (`Makefile`).
- **Peripherals & Pin Mapping (from `mcal/*.c`, `startup.s`, `drivers/*.c`):**
  - `USART1` (9600 bps, IRQ 37, SenseAir S8): `PA9` TX, `PA10` RX (`mcal/usart_reg.c`).
  - `USART2` (9600 bps, IRQ 38, Winsen ZH03B): `PA2` TX, `PA3` RX (`mcal/usart_reg.c`).
  - `USART3` (115200 bps, IRQ 39, ESP32 Gateway RS485): `PB10` TX, `PB11` RX, `PB1` DE/RE (LOW=RX) (`mcal/usart_reg.c`).
  - `I2C1` (silicon disabled; bit-banged open-drain ~80 kHz w/ 9-clock recovery): `PB6` SCL, `PB7` SDA (`mcal/i2c_reg.c`). Devices: SHT31 (`0x44`/`0x45`), SGP40 (`0x59`), BME680 (`0x76`/`0x77`, ID `0x61`), BH1750 (`0x23`/`0x5C`) (`drivers/sensors_rtos.c`).
  - `SPI1` + `DMA1_Channel3` (IRQ 13, ILI9341 TFT): remapped (`SPI1_REMAP=1`, `SWJ_CFG=010` keeps SWD) to `PB3` SCK, `PB4` LCD_CS (GPIO), `PB5` MOSI; plus `PB12` LCD_DC, `PB13` LCD_RST (`mcal/spi_dma_reg.c`, `drivers/ili9341.c`).
  - Board I/O & watchdog (`mcal/pwr_iwdg_reg.c`): `PC13` LED (active LOW), `PB8` LCD backlight (GPIO toggled by TIM4 Update/CC3 interrupts, 2 kHz, 4000 steps; AF CH3 output did not light this board; `board_lcd_set_brightness(0..100)`), `PB9` external alarm LED (active HIGH, blinks ~1 Hz while `alarm_mask != 0`; wire PB9 -> 330 ohm -> LED anode, cathode -> GND; `board_alarm_led()`), `PB15` `NODE_ID` jumper (pull-up: GND=`0x01`, open=`0x02`), `PA0` wake button (`EXTI0` falling, IRQ 6). `IWDG`: PR `/64`, RLR `3750` (~6 s), halted on debug (`DBGMCU_CR` bit 8).

## Repo Layout
**Repo is split into `stm32_node/` (firmware), `esp32_gateway/` (ESP32 gateway) and `docs/`. All STM32 paths in this file (`main.c`, `rtos/`, `mcal/`, `drivers/`, `Makefile`, `build/`, `read_rtos.py`) are relative to `stm32_node/`.**

| Path | Purpose | Key Files |
|---|---|---|
| `stm32_node/` | STM32F103 entry point, build, linker, startup, live debugger | `main.c`, `Makefile`, `linker.ld`, `startup.s`, `read_rtos.py` |
| `stm32_node/rtos/` | Custom preemptive priority RTOS kernel & Cortex-M3 port | `rtos.h`, `rtos_kernel.c`, `rtos_port.s` |
| `stm32_node/mcal/` | Register-level MCU peripheral drivers (no HAL/CMSIS) | `stm32f103_regs.h`, `usart_reg.c`, `i2c_reg.c`, `spi_dma_reg.c`, `pwr_iwdg_reg.c` |
| `stm32_node/drivers/` | Sensors, ILI9341 display, gateway protocol, shared IPC | `app_shared.h`, `sensors_rtos.c`, `gateway_proto.c`, `ili9341.h`, `ili9341.c` |
| `stm32_node/build/` | Compiled firmware outputs (tracked in git) | `firmware.elf`, `firmware.bin` |
| `esp32_gateway/` | ESP32 (Arduino-ESP32 + FreeRTOS): UART from 2 STM nodes -> Wi-Fi -> HTTPS -> ThingsBoard | `esp32_gateway.ino`, `gw_proto.h/.cpp` (pure C++, host-testable), `config.h`, `secrets.example.h`, `DATAFLOW.md`, `test/` |
| `docs/` | Course material + knowledge map | `docs/_knowledge-map/STATUS.md` |

**ESP32 gateway:** protocol must stay byte-identical to `stm32_node/drivers/gateway_proto.c` (frame, 30-byte DATA payload layout, CRC16-Modbus). Host test: `sh esp32_gateway/test/run_test.sh` (compares against a copy of the STM frame builder). `esp32_gateway/secrets.h` is git-ignored: never commit Wi-Fi/ThingsBoard secrets. The sketch compiles with `arduino-cli` (core `esp32:esp32`, board `esp32:esp32:esp32`), is flashed over `/dev/cu.usbserial-0001`, and was observed running with both STM nodes (0 CRC errors) and HTTP 200 from ThingsBoard. ESP32 averages frames per node over `CLOUD_PUSH_MS` (16 s demo) and pushes at once on alarm change; STM keeps sending DATA every >=4 s (see `docs/timing/PROPOSAL.md`). VOC alarm is suppressed for the first 60 s after boot (SGP40 warm-up). Telemetry goes by ThingsBoard HTTP Device API (`POST https://<host>/api/v1/<token>/telemetry`, port 443, matching report slide 7); MQTT ports 1883/8883 of the HUST server are NOT reachable (Cloudflare). One access token per node (`TB_TOKEN_NODE1/2` in `secrets.h`); TLS uses `setInsecure()` (demo).

## Build / Flash / Test Commands
Exact targets from `stm32_node/Makefile` (run from `stm32_node/`, i.e. `cd stm32_node` first):
```sh
make              # builds build/firmware.elf (runs arm-none-eabi-size) and build/firmware.bin (target: all)
make flash        # openocd -f interface/stlink.cfg -c "set CPUTAPID 0x2ba01477" -f target/stm32f1x.cfg -c "program build/firmware.elf verify reset exit"
make read         # python3 read_rtos.py (reads 46 words of g_diag from target RAM via openocd + arm-none-eabi-nm)
make clean        # rm -rf build
```
- **Tests:** No STM32 unit-test framework exists. The only host test is for the ESP32 protocol layer: `sh esp32_gateway/test/run_test.sh`.
- **Note:** `arm-none-eabi-*` and `openocd` were not installed in the environment where this file was drafted, so `make` build output is **UNVERIFIED** here (`make -n -B all` matched the `Makefile` rules).

## RTOS Architecture
Preemptive priority scheduler (`rtos/rtos_kernel.c`, `rtos/rtos_port.s`): higher numeric `prio` runs first; `SysTick_Handler` ticks every 1 ms with 5 ms round-robin for equal-priority tasks; `SVC_Handler` starts the first task on PSP; `PendSV_Handler` swaps R4-R11. `RTOS_MAX_TASKS = 12U` (11 active). Primitives: `rtos_mutex_t` (priority inheritance), `rtos_event_t` (32-bit flags), `rtos_queue_t` (ring buffer), `rtos_sched_lock/unlock`.

| ID | Name (`main.c` / `rtos_kernel.c`) | Entry | Prio | Stack | Timing / Trigger |
|---|---|---|---|---|---|
| 0 | `Idle_PwrSave` | `idle_task_entry` | 0 | 256 B (64w) | Continuous `__WFI()` (`SLEEPDEEP=0`) |
| 1 | `T1_SHT31` | `Task_SHT31` | 3 | 512 B (128w) | Periodic 1000 ms (+20 ms ADC wait) |
| 2 | `T2_SGP40` | `Task_SGP40` | 3 | 512 B (128w) | Periodic 1000 ms (+35 ms heater wait) |
| 3 | `T3_BME680` | `Task_BME680` | 3 | 640 B (160w) | Periodic 3000 ms (+180 ms heater wait; Bosch Low Power rate) |
| 4 | `T4_BH1750` | `Task_BH1750` | 3 | 512 B (128w) | Periodic 1000 ms (+180 ms init wait) |
| 5 | `T5_ZH03B` | `Task_ZH03B` | 4 | 512 B (128w) | Periodic 200 ms |
| 6 | `T6_SenseAir` | `Task_SenseAir` | 4 | 512 B (128w) | Periodic 2000 ms (+80 ms RX wait) |
| 7 | `T7_Packager` | `Task_Packager` | 3 | 640 B (160w) | `g_sensor_events` (`SENS_ALL_MASK`, 1000 ms timeout) + `rtos_delay(500U)`; GW queue push >=4000 ms |
| 8 | `T8_Monitor` | `Task_Monitor` | 5 | 640 B (160w) | `g_q_monitor` recv (500 ms timeout); IWDG check >=2000 ms |
| 9 | `T9_Gateway` | `Task_Gateway` | 5 | 768 B (192w) | `g_q_gateway` recv (100 ms timeout); PING >=3000 ms, offline >9000 ms |
| 10 | `T10_LCD_TFT` | `Task_LCD` | 2 | 1024 B (256w) | `SYS_EVT_LCD_REFRESH` (1000 ms timeout) |

**Shared objects (`drivers/app_shared.h`, defined in `main.c` / `drivers/sensors_rtos.c`):**
- `g_diag` (`volatile RtosDiag_t`, 46 x `uint32_t`/`int32_t` words read by `read_rtos.py`).
- `g_latest_pkt` (`SensorPacket_t`), `g_voc_level` (`volatile uint8_t`: 0=GOOD, 1=FAIR, 2=HIGH).
- `g_i2c1_mutex` (serializes I2C1 bus access across tasks 1-4).
- `g_sensor_events` (`SENS_BIT_*`, mask `0x3F`), `g_hb_events` (`HB_BIT_*`, `HB_CORE_MASK = bits 6|7|8`), `g_sys_events` (`SYS_EVT_USER_WAKE/LCD_REFRESH/ALARM/POWER_SAVE`).
- `g_q_monitor`, `g_q_gateway` (capacity 4 `SensorPacket_t` each).
- Gateway frame (`drivers/gateway_proto.c`): `[0xAA 0x55][NODE_ID][TYPE][SEQ][LEN][PAYLOAD<=36B][CRC16_L CRC16_H]` (Modbus CRC16; `DATA=0x01`, `PING=0x02`, `PONG=0x03`, `ACK=0x04`).

## Conventions
- **Register access:** Direct memory-mapped `REG32(addr)` macros in `mcal/stm32f103_regs.h` (no CMSIS/HAL/LL). Keep `sp` at offset 0 of `rtos_tcb_t` (required by `rtos/rtos_port.s`).
- **Naming:** Tasks `Task_<Name>` (IDs `T1_<Name>`..`T10_<Name>`); MCAL `<periph>_<action>`; globals `g_*`; file-statics `s_*`; macros `UPPER_SNAKE_CASE`; types `snake_case_t` (`rtos/`) or `PascalCase_t` (`app_shared.h`).
- **File organization:** Keep register-level code in `mcal/`, kernel code in `rtos/`, device/app tasks in `drivers/`, init and `Task_LCD` in `main.c`. Update `read_rtos.py` if `RtosDiag_t` layout or task order changes.
- **Comments language:** Primarily Vietnamese (with mixed ASCII/non-diacritic Vietnamese and English identifiers).
- **C standard/style:** Freestanding C with `-nostdlib` (no libc `memcpy`/`printf`); integer/fixed-point math only (no FPU).

## Known Issues / Open Items
- **Unverified RTOS timing/structure (from commit `49740d9`):** `"sửa code test mạch chưa đối chiếu lại các chu kì, cấu trúc RTOS"` — circuit-test edits have NOT yet had RTOS task periods/cycles or structure re-verified.
- **Temporary test settings enabled:** `SCREEN_ALWAYS_ON` is `1` (`drivers/app_shared.h`), bypassing the 60 s backlight sleep (`drivers/gateway_proto.c`). `bme_diag()` prints raw BME680 chip ID and scanned I2C addresses on the LCD when offline (`main.c`).
- **Stale comment in `main.c`:** Line 196 comments `PA4/5/7 + PB12/13` for SPI1, but `mcal/spi_dma_reg.c` actually remaps SPI1 to `PB3/PB4(CS)/PB5` + `PB12/PB13`.
- **VOC alarm doc/code mismatch:** `drivers/app_shared.h` comment says `ALARM_HIGH_VOC` is `SGP40 SRAW > 32000`, but `drivers/gateway_proto.c` triggers on `g_voc_level >= 2U` (relative drop heuristic in `drivers/sensors_rtos.c`, not Sensirion VOC Index).
- **IWDG heartbeat check scope:** `Task_Monitor` only verifies `HB_CORE_MASK` (Packager, Gateway, LCD) before kicking IWDG; sensor tasks (bits 0-5) are cleared (`0x1FFU`) without being gated (`drivers/gateway_proto.c`).
- **Concurrency:** `g_latest_pkt` is copied across `Task_Packager` and `Task_LCD` without a mutex (potential struct tearing).
- **I2C error recovery:** Only `Task_SHT31` has a 3-fail recovery + soft-reset counter; `Task_SGP40` and `Task_BME680` do not clear `online_mask` or re-probe after repeated failures (`drivers/sensors_rtos.c`). `i2c1_init_100khz()` is actually ~80 kHz bit-bang.
- **Hardcoded `read_rtos.py` contract:** `NUM_WORDS = 46` and `TASK_NAMES` must stay in sync with `RtosDiag_t` and `main.c` task creation order.

## Do-Not Rules
- Do **not** commit or push without explicit user instruction.
- Do **not** delete or casually run `make clean` — `build/firmware.elf` and `build/firmware.bin` are tracked in git (and `.DS_Store` is also tracked).
- Do **not** introduce CMSIS/HAL/stdlib dependencies or floating-point math unless explicitly requested.
- Do **not** reorder fields in `RtosDiag_t` or change `rtos_tcb_t.sp` offset 0 without updating `read_rtos.py` / `rtos/rtos_port.s`.
- Do **not** create `GEMINI.md` or `CLAUDE.md`; keep shared agent context in `AGENTS.md`.
