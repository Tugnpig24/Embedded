# Luồng dữ liệu: Cảm biến → STM32 (RTOS) → ESP32 → ThingsBoard

Tài liệu để trình bày khi báo cáo. Mỗi chặng ghi **code ở đâu** và **lý thuyết nào của môn học** giải thích nó.
Số trang lấy từ bản đồ tri thức `docs/_knowledge-map/` (chỉ kiểm bằng script là số trang nằm trong tài liệu; nhóm C đã đối chiếu tay thêm) — cần mở đúng slide kiểm lại trước khi trích trong báo cáo.

```
[6 cảm biến] --I2C1/USART1/USART2--> T1..T6 --Event flags--> T7 Packager --Queue--> T9 Gateway
   --USART3 115200, khung CRC16--> ESP32 (UART2 / UART1) --Queue--> Uplink --Wi-Fi/HTTPS--> ThingsBoard
                                          ^----------- ACK / PONG ------------|  (trả lời ở tầng liên kết)
```

## Các chặng

| # | Chặng | Code | Cơ chế / lý thuyết | Tài liệu (bản đồ tri thức) |
|---|---|---|---|---|
| 1 | Đọc 4 cảm biến I2C + 2 UART | `stm32_node/drivers/sensors_rtos.c` (`Task_SHT31`…`Task_SenseAir`) | Mỗi cảm biến một task chu kỳ; bus I2C1 dùng chung → **mutex có priority inheritance**; UART nhận bằng ngắt + ring buffer 64 B; ZH03B parse bằng **FSM** | `13_Operating-System-Shared-Resources.pdf` p.1-9; `Ch3_Cau-truc-phan-mem-nhung.pptx` p.43-99 (FSM), p.118-126 (ngắt) |
| 2 | Báo "có dữ liệu mới" | `g_sensor_events` (mask `0x3F`) | **Event flags** 32-bit: Packager chờ đủ/bất kỳ bit | `Ch7_FreeRTOS.pdf` p.148-161 |
| 3 | Đóng gói snapshot | `Task_Packager` (T7), `gateway_proto.c` | Mô hình **producer–consumer**: ném `SensorPacket_t` vào hai **message queue** (`g_q_monitor` mỗi vòng, `g_q_gateway` mỗi ≥4000 ms) | `RTOS_Basics_Queue.pdf` p.1-3; `Use_of_Queue.pdf` p.1-3 |
| 4 | Dựng khung + gửi | `Task_Gateway` (T9, prio 5), `usart3_send` (`mcal/usart_reg.c`) | Khung nhị phân có header, độ dài, **CRC16-Modbus** (toàn vẹn dữ liệu); gửi polling TC rồi mới hạ DE | `Ch2_Lap-trinh-C-nhung.pptx` p.170-171 (checksum/nhận chuỗi byte); `Industrial-Networks_…pptx` p.45-56 (Modbus) |
| 5 | Đường truyền STM ↔ ESP | UART3 PB10/PB11 ↔ ESP32 GPIO16/17 (node A), GPIO26/25 (node B) | Điểm-điểm 115200 8N1, 3,3 V, GND chung. **Master/slave, Tick/ACK, phát hiện mất kết nối** | `WD-and-Multi-Processor-Systems_I.pptx` p.47-85, p.105-107 |
| 6 | ESP32 nhận khung | `gw_proto.cpp` (`Parser`), `esp32_gateway.ino` (`taskNodeRx`) | **FSM 9 trạng thái** nhận từng byte, kiểm CRC; trả **ACK/PONG** ngay lập tức | `Ch3_Cau-truc-phan-mem-nhung.pptx` p.43-99 |
| 7 | Chuyển sang mạng | `taskNodeRx` → queue → `taskUplink` | ESP32 chạy **FreeRTOS** (cùng họ với kernel môn học): task ưu tiên, queue giữa 2 task, timeout chống treo | `Ch7_FreeRTOS.pdf`; `Use_of_Queue.pdf` |
| 8 | Lên cloud | `taskUplink` (chờ Wi-Fi → lấy queue → HTTP POST), `telemetry_to_json_flat` | Kiến trúc IoT phân tầng **Node → Gateway → Cloud**; HTTP POST (REST) lên ThingsBoard; mất Wi-Fi thì bỏ gói, ACK đã trả ở tầng UART | `TI-IoT-Technology-Overview.pdf` p.9-14; `ARM-IoT-Solution-Overview.pdf` p.4-6 |
| 9 | Giám sát sống | `taskSupervisor` (ESP), `Task_Monitor` + IWDG (STM) | **Timeout / heartbeat / watchdog**: mất 9 s không có khung → offline | `WD-and-Multi-Processor-Systems_I.pptx` p.22-46 (watchdog) |

## Khung truyền (STM32 ↔ ESP32)

`[0xAA 0x55][NODE_ID][TYPE][SEQ][LEN][PAYLOAD ≤ 36 B][CRC16_L][CRC16_H]` — CRC16-Modbus (init `0xFFFF`, đa thức `0xA001`) tính trên mọi byte trước CRC, gửi byte thấp trước. Số nhiều byte: little-endian.

| TYPE | Tên | Hướng | Ý nghĩa |
|---|---|---|---|
| `0x01` | DATA | STM → ESP | 30 B số liệu (bảng dưới), mỗi ≥ 4000 ms |
| `0x02` | PING | STM → ESP | Hỏi còn sống, mỗi 3000 ms (4 B tick) |
| `0x03` | PONG | ESP → STM | Trả lời PING, giữ nguyên SEQ; LEN = 4 mang giờ NTP (giây trong ngày, UTC+7) hoặc 0 nếu chưa có giờ |
| `0x04` | ACK | ESP → STM | Xác nhận DATA, giữ nguyên SEQ; payload giờ như PONG; STM hiển thị đồng hồ |

STM đánh dấu `gw_online = 1` khi nhận PONG hoặc ACK, và về 0 nếu > 9000 ms không có phản hồi (kiểm tra ở mốc PING 3 s).

## Payload DATA (30 byte, little-endian)

| Offset | Kiểu | Trường | Đơn vị / ghi chú |
|---|---|---|---|
| 0 | u8 | `online_mask` | bit0 SHT31, 1 SGP40, 2 BME680, 3 BH1750, 4 ZH03B, 5 SenseAir |
| 1 | u8 | `alarm_mask` | bit0 PM2.5>50, bit1 CO₂>1000, bit2 T>38 °C, bit3 VOC cao |
| 2 | **i16** | `sht31_temp_x100` | °C × 100 (có thể âm) |
| 4 | u16 | `sht31_rh_x100` | %RH × 100 |
| 6 | u16 | `sgp40_sraw` | giá trị thô SGP40 |
| 8 | **i16** | `bme680_temp_x100` | °C × 100 (có thể âm) |
| 10 | u32 | `bme680_press_pa` | Pa (÷100 = hPa) |
| 14 | u16 | `bme680_hum_x100` | %RH × 100 |
| 16 | u32 | `bme680_gas_ohm` | Ω |
| 20 | u16 | `bh1750_lux` | lux |
| 22 / 24 / 26 | u16 | `zh03b_pm1 / pm25 / pm10` | µg/m³ |
| 28 | u16 | `s8_co2_ppm` | ppm |

Số liệu dùng **số nguyên fixed-point (×100)**, không float — đúng ràng buộc "không FPU" của dự án.

## Thời gian (khớp hai phía)

| Việc | Chu kỳ / ngưỡng | Nằm ở |
|---|---|---|
| DATA lên ESP | ≥ 4000 ms (> chu kỳ chậm nhất BME680 3 s) | `Task_Packager` |
| Đẩy lên cloud | 16 s (`CLOUD_PUSH_MS`, trung bình 4 gói) hoặc ngay khi cờ cảnh báo đổi | `taskUplink` (ESP) |
| PING | 3000 ms | `Task_Gateway` |
| Offline | > 9000 ms | STM: `Task_Gateway`; ESP: `taskSupervisor` (`NODE_OFFLINE_MS`) |
| Thời gian phát 1 khung DATA (38 B @115200) | ≈ 3,3 ms | polling, chặn task lúc phát |

## Quyết định thiết kế (để trả lời hội đồng)

1. **ACK/PONG trả ở tầng liên kết, trước khi đẩy lên cloud** → mất Wi-Fi/cloud thì STM vẫn thấy gateway "online"; trạng thái cloud tách riêng (ESP báo `connect/disconnect` cho ThingsBoard).
2. **Mỗi node một cổng UART riêng**, hai FSM parser độc lập, không cần khóa. Mở rộng nhiều node → bus RS485 + master/slave (Modbus RTU): phần cứng điều khiển DE/RE (`PB1`) và `NODE_ID` đã có sẵn trong thiết kế.
3. **Cảm biến offline không đẩy lên cloud** (chỉ đẩy trường có bit trong `online_mask`), tránh số liệu cũ/0 gây hiểu nhầm.
4. **Không gắn `ts` từ ESP32**: ThingsBoard gán thời gian nhận. NTP chỉ dùng để STM hiển thị đồng hồ (giờ trong ngày gửi trong ACK/PONG).
6. **Trung bình cửa sổ 16 s + đẩy theo sự kiện**: lọc nhiễu, giảm tải cloud; cờ cảnh báo đổi thì đẩy ngay (xem `docs/timing/PROPOSAL.md`).
5. **HTTP Device API** (`POST /api/v1/<token>/telemetry`, cổng 443): khớp slide 7. Mỗi node một thiết bị và một token. Đã thử MQTT nhưng cổng 1883/8883 của máy chủ bị chặn (sau Cloudflare); HTTP qua 443 chạy được (đã kiểm: HTTP 200).
