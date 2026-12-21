# esp32_gateway — ESP32 Gateway (UART ↔ Wi-Fi ↔ ThingsBoard)

Framework: **Arduino-ESP32** (chạy trên FreeRTOS). Không cần thư viện ngoài (HTTPClient/WiFiClientSecure có sẵn trong core).
Luồng dữ liệu và ánh xạ lý thuyết: [DATAFLOW.md](DATAFLOW.md).

## File
| File | Việc |
|---|---|
| `esp32_gateway.ino` | 4 task FreeRTOS: 2× nhận UART, uplink Wi-Fi/HTTPS, giám sát timeout, in trạng thái |
| `gw_proto.h/.cpp` | Giao thức: CRC16, FSM parser, giải mã payload, tạo JSON. **Không phụ thuộc Arduino** → test được trên máy |
| `config.h` | Chân UART, tốc độ, timeout, ưu tiên task |
| `secrets.example.h` | Mẫu cấu hình Wi-Fi / ThingsBoard → copy thành `secrets.h` (đã nằm trong `.gitignore`) |
| `test/` | Test giao thức trên máy tính |

## Đấu nối (3,3 V, nối chéo TX/RX, GND chung)
| STM32 (USART3) | ESP32 |
|---|---|
| Node A: PB10 (TX) → | GPIO16 (RX2) |
| Node A: PB11 (RX) ← | GPIO17 (TX2) |
| Node B: PB10 (TX) → | GPIO26 (RX1) |
| Node B: PB11 (RX) ← | GPIO25 (TX1) |
Không dùng GPIO1/3 (UART0 = USB nạp code).

## ThingsBoard
1. Tạo **2 thiết bị** (Node-01, Node-02), copy **access token** của từng thiết bị vào `secrets.h` (`TB_TOKEN_NODE1`, `TB_TOKEN_NODE2`). Node có PB15 nối GND = NODE_ID 1, để hở = NODE_ID 2.
2. ESP32 gửi `POST https://<TB_HOST>/api/v1/<token>/telemetry` (JSON phẳng) qua cổng 443. Thành công = HTTP 200; sai token = 401.
3. Máy chủ HUST nằm sau Cloudflare nên cổng MQTT 1883/8883 không thông, vì vậy dùng HTTP (cũng khớp slide 7).
4. TLS dùng `setInsecure()` (không kiểm chứng chỉ) cho demo; muốn chặt hơn thì `setCACert()`.

## Nạp code (Arduino IDE)
Cài board "esp32" (Espressif), mở `esp32_gateway.ino`, chọn "ESP32 Dev Module", nạp; mở Serial Monitor 115200.

## Test giao thức trên máy (không cần ESP32)
```sh
sh test/run_test.sh
```
Nếu link báo lỗi SDK (macOS): `SDKROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk sh test/run_test.sh`
