# 01. Hệ thống: sự thật đã chốt (đối chiếu code 2026-12-22)

## 1. Kiến trúc tổng thể

```
[6 cảm biến]--I2C1/USART1/USART2--> STM32F103 (RTOS tự viết, 11 task) --USART3 115200--> ESP32 (FreeRTOS) --Wi-Fi/HTTPS 443--> ThingsBoard
   Node 1 (NODE_ID=1)  ─┐                                               UART1 (GPIO26 RX/25 TX)  ┐
   Node 2 (NODE_ID=2)  ─┴─ mỗi node một cổng UART riêng ───────────────> UART2 (GPIO16 RX/17 TX)  ┘
                                       <---- ACK / PONG (kèm giờ NTP) ----
```
- Hai node STM32 giống nhau; `NODE_ID` đọc từ PB15 (nối GND = 1, để hở = 2).
- Quyết định: **giữ UART điểm-điểm**, mỗi node một cổng UART riêng của ESP32. Mở rộng nhiều node thì dùng RS485/Modbus RTU (chỉ là hướng phát triển, không xây).

## 2. Phần cứng STM32 (từ `AGENTS.md` và `mcal/*.c`)

| Ngoại vi | Chân | Thiết bị |
|---|---|---|
| USART1 9600 | PA9/PA10 | Senseair S8 (CO2, Modbus, 5 V) |
| USART2 9600 | PA2/PA3 | Winsen ZH03B (PM1/2.5/10, tự gửi khung, 5 V) |
| USART3 115200 | PB10/PB11 (+PB1 DE/RE) | ESP32 gateway |
| I2C bit-bang ~80 kHz | PB6 SCL / PB7 SDA | SHT31 (0x44), SGP40 (0x59), BME680 (0x76/0x77), BH1750 (0x23) |
| SPI1 + DMA (remap) | PB3 SCK, PB5 MOSI, PB4 CS, PB12 DC, PB13 RST | TFT ILI9341 2.4" 320x240 |
| PB8 | GPIO điều khiển bằng ngắt TIM4 | Đèn nền TFT, PWM 2 kHz, 4000 bước |
| PB9 | GPIO | LED cảnh báo ngoài (330 Ω), nháy khi có cảnh báo |
| PC13 | GPIO | LED heartbeat (xanh, trên board) |
| PA0 | EXTI0 | Nút: đánh thức màn hình / xoay độ sáng 100-60-30-15 % |
| PB15 | GPIO kéo lên | Jumper NODE_ID |
| IWDG | - | ~6 s, chỉ kick khi 3 task lõi (Packager, Gateway, LCD) còn sống |

Không dùng HAL/CMSIS/stdlib, không float (số nguyên ×100). Xung nhịp HSI 8 MHz.
**Cần kiểm chứng:** ST-Link đọc ID thiết bị `0x10010414` và 256 KB flash, trong khi slide/AGENTS.md ghi STM32F103C8T6 (64 KB). Nếu chip thật không phải C8T6, ghi đúng loại chip trong báo cáo.
Cảm biến đang có trên mạch thật: node 2 có 5/6 cảm biến online (BME680 không có); node 1 chỉ gắn BH1750 (lúc kiểm tra).

## 3. RTOS tự viết (`stm32_node/rtos/`)

Preemptive theo mức ưu tiên (số lớn chạy trước), SysTick 1 ms, round-robin 5 ms cho task cùng mức, PendSV đổi ngữ cảnh R4-R11, SVC khởi động. Có mutex (kế thừa ưu tiên), event flags 32 bit, queue vòng, khóa scheduler.

| ID | Task | Ưu tiên | Chu kỳ / kích hoạt |
|---|---|---|---|
| 0 | Idle_PwrSave | 0 | `WFI` liên tục (tiết kiệm điện) |
| 1 | T1_SHT31 | 3 | 1000 ms (+20 ms chờ chuyển đổi) |
| 2 | T2_SGP40 | 3 | 1000 ms (+35 ms) |
| 3 | T3_BME680 | 3 | **3000 ms** (+180 ms) |
| 4 | T4_BH1750 | 3 | 1000 ms (+180 ms) |
| 5 | T5_ZH03B | 4 | 200 ms (rút byte từ ring buffer; cảm biến tự gửi mỗi 1 s) |
| 6 | T6_SenseAir | 4 | 2000 ms (+80 ms chờ phản hồi) |
| 7 | T7_Packager | 3 | chờ `g_sensor_events`; đẩy gói vào queue gateway mỗi **≥ 4000 ms** |
| 8 | T8_Monitor | 5 | recv queue 500 ms; kiểm cảnh báo, LED PB9, nút PA0, kick IWDG mỗi 2 s |
| 9 | T9_Gateway | 5 | recv queue 100 ms; DATA khi có gói, PING mỗi 3000 ms, offline sau > 9000 ms |
| 10 | T10_LCD_TFT | 2 | refresh theo event hoặc 1000 ms |

Đối tượng dùng chung: `g_i2c1_mutex` (tuần tự hóa bus I2C cho task 1-4), `g_sensor_events` (mask 0x3F), `g_hb_events` (heartbeat cho watchdog), `g_sys_events`, hai queue 4 gói `SensorPacket_t` (`g_q_monitor`, `g_q_gateway`).

## 4. Giao thức STM32 ↔ ESP32

Khung nhị phân: `[AA 55][NODE_ID][TYPE][SEQ][LEN][PAYLOAD ≤ 36 B][CRC16 thấp][CRC16 cao]`, CRC16-Modbus (init 0xFFFF, đa thức 0xA001), little-endian.

| TYPE | Tên | Hướng | Payload |
|---|---|---|---|
| 0x01 | DATA | STM→ESP | 30 B số liệu (bảng ở `esp32_gateway/DATAFLOW.md`), mỗi 4 s |
| 0x02 | PING | STM→ESP | 4 B tick, mỗi 3 s |
| 0x03 | PONG | ESP→STM | 4 B giờ trong ngày (giây, UTC+7) hoặc rỗng nếu chưa có NTP |
| 0x04 | ACK | ESP→STM | như PONG, giữ nguyên SEQ của DATA |

- STM `gw_online=1` khi nhận PONG/ACK, về 0 nếu > 9 s không có.
- ESP trả ACK/PONG ngay ở tầng UART, **trước** khi đẩy lên cloud: mất Wi-Fi thì STM vẫn thấy gateway online.
- Giờ NTP chỉ dùng để STM hiển thị đồng hồ; dấu thời gian telemetry vẫn do ThingsBoard gán khi nhận.
- Thời gian phát 1 khung DATA 38 B @115200 ≈ 3,3 ms.

## 5. Chuỗi chu kỳ (điểm mấu chốt cho báo cáo)

| Tầng | Chu kỳ | Lý do |
|---|---|---|
| Lấy mẫu cảm biến | 1 s (SHT31, SGP40, BH1750), 3 s (BME680), 2 s (S8), ZH03B tự gửi 1 s | Theo datasheet: SGP40 cần đúng 1 s/mẫu; BME680 Bosch Low Power = 3 s |
| STM → ESP (DATA) | **4 s** | Lớn hơn chu kỳ chậm nhất (BME680 3 s) để mỗi gói có dữ liệu mới của mọi cảm biến |
| ESP → ThingsBoard | **16 s** (= 4 gói, trung bình cửa sổ) + **đẩy ngay khi cờ cảnh báo đổi** | Demo; triển khai thật đặt 60 s (RESET Air Grade A: ≥ 1 điểm/phút; WELL v2 ≤ 10 phút) |
| PING / offline | 3 s / 9 s | Phát hiện mất liên kết |

Cảm biến offline không đẩy lên cloud và không kéo trung bình về 0 (đếm mẫu riêng cho từng cảm biến). Cảnh báo VOC bị chặn 60 s đầu sau khi bật (SGP40 cần < 60 s ổn định).
Cảnh báo: PM2.5 > 50, CO2 > 1000 ppm, T > 38 °C, VOC mức cao (điều kiện này khác `app_shared.h` cũ ghi SRAW > 32000: code dùng mức tương đối `g_voc_level ≥ 2`).

## 6. ESP32 gateway (`esp32_gateway/`)

- 5 task FreeRTOS: 2× `taskNodeRx` (FSM 9 trạng thái nhận khung, trả ACK/PONG), `taskUplink` (duy nhất đụng mạng), `taskSupervisor` (offline > 9 s), `taskStatus` (log 5 s).
- Queue 8 phần tử giữa Rx và Uplink; queue đầy thì bỏ gói cũ, không chặn.
- `gw::Aggregator` (C++ thuần, có test trên máy): trung bình theo cửa sổ, làm tròn, xử lý nhiệt độ âm, `alarm_mask` lấy theo mẫu mới nhất.
- Đẩy: `POST https://<host>/api/v1/<token>/telemetry`, JSON phẳng, mỗi node một thiết bị và một token (ThingsBoard không có HTTP gateway API). HTTP 200 = OK.
- Đã thử MQTT nhưng cổng 1883/8883 của máy chủ HUST (sau Cloudflare) bị chặn; chỉ 80/443 thông, nên dùng HTTPS (khớp slide 7 ghi HTTP).
- Host test: `SDKROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk sh esp32_gateway/test/run_test.sh` (kết quả ALL CHECKS PASSED: vector CRC, khung giống hệt bộ dựng của STM, parser, JSON, Aggregator).

## 7. Giao diện màn hình node

Header "STM32 RTOS NODE-n" + `GW:OK/GW:WAIT`; 6 thẻ (SHT31, ZH03B, S8, SGP40, BME680, BH1750) hiện giá trị 1 và 2 cùng mức đánh giá (GOOD/FAIR/HIGH, DARK/INDOOR/BRIGHT); chân trang: **`TIME hh:mm:ss` theo giờ ESP/NTP** và `NORMAL/ALARM!`. Nút PA0 đổi độ sáng. LED PB9 nháy ~1 Hz khi có cảnh báo.

## 8. Phần ThingsBoard (do bạn Đức làm, xem `report.md`)

Dashboard `env-embedded`: 6 thẻ KPI, biểu đồ CO2/lux/VOC, bảng `All Nodes Telemetry`, chọn Node-01/Node-02 bằng bấm hàng; cột cảnh báo đỏ/xanh. Thiết bị trên server: `Node-01` và `Node-02` (mỗi cái một token).
