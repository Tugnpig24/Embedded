# Report: KiCad Schematic Spec & ThingsBoard Dashboard `env-embedded`

## SUMMARY
- Đã tạo [docs/KICAD_SCHEMATIC_SPEC.md](docs/KICAD_SCHEMATIC_SPEC.md) đặc tả sơ đồ nguyên lý dạng khối module cho **STM32F103 Node** (nguồn Pin → TP4056 bảo vệ → Boost XT3608 `+5V` → AMS1117 `+3V3`, 4 cảm biến I2C, 2 cảm biến UART, màn hình ILI9341 SPI1 remap, nút `PA0`, jumper `PB15`, LED cảnh báo ngoài `PB9` qua 330 Ω) và kết nối UART về **ESP32 Gateway** (`maylab3` / KiCad MCP).
- Đã cập nhật và lưu dashboard **`env-embedded`** trên ThingsBoard (`https://c7.hust-2slab.org/dashboards/f1dc4900-fd51-11f1-b87c-5dd91eb4253b`) theo lưới 24 cột 6 hàng (`1920×1080`, không tràn ngang).
- Đã thêm bảng ngang **`All Nodes Telemetry (Click Node-01 or Node-02 to Update KPI Cards)`** ở Hàng 6 hiển thị đủ 14 cột dữ liệu cho cả `Node-01` và `Node-02`.
- Đã thêm alias **`SelectedNode`** (`Entity from dashboard state`, mặc định **`Node-02`**) và action `On row click` trên cả bảng `All Nodes Telemetry` lẫn `Node Status & Alarms` — nhấn chọn hàng `Node-01` hoặc `Node-02` sẽ đổi ngay cả 6 thẻ KPI trên đầu (kèm tên node `· Node-01` / `· Node-02`).
- Đã tách riêng biểu đồ **CO₂**, **Light (`lux`)**, **VOC Raw (`voc_raw`)**, và đổi màu 4 cột alarm (`ALARM` nền đỏ `#D32F2F`, `OK` nền xanh nhạt `#E8F5E9`).

## EVIDENCE
- Đối chiếu chân kết nối cho `docs/KICAD_SCHEMATIC_SPEC.md`:
  - `stm32_node/mcal/usart_reg.c:30-113` — USART1 `PA9/PA10` (S8 9600), USART2 `PA2/PA3` (ZH03B 9600), USART3 `PB10/PB11` + `PB1` DE/RE (Gateway 115200).
  - `stm32_node/mcal/i2c_reg.c:36-47` — bit-bang Open-Drain I2C1 `PB6` (SCL), `PB7` (SDA) ~80 kHz.
  - `stm32_node/mcal/spi_dma_reg.c:14-25` — SPI1 remap `PB3` (SCK), `PB4` (CS), `PB5` (MOSI) + `PB12` (DC), `PB13` (RST).
  - `stm32_node/mcal/pwr_iwdg_reg.c:59-103` — `PC13` LED trạng thái, `PB9` LED cảnh báo ngoài (active HIGH, `board_alarm_led()`), `PB8` backlight PWM (TIM4 ISR), `PB15` jumper `NODE_ID`, `PA0` nút Wake (`EXTI0`).
  - `esp32_gateway/config.h:5-10` — Node A UART2 `GPIO16/17`, Node B UART1 `GPIO26/25` @ 115200 bps.
- Kiểm tra mạng (2026-12-21):
  - `nc -zv -G 4 c7.hust-2slab.org 1883` → `Operation timed out` / `No route to host`
  - `nc -zv -G 4 c7.hust-2slab.org 8883` → `Operation timed out` / `No route to host`
  - `nc -zv -G 4 c7.hust-2slab.org 443` → `succeeded`
  - `curl -sI --max-time 5 https://c7.hust-2slab.org/home` → `HTTP/2 200`, `server: cloudflare`
- ThingsBoard (`https://c7.hust-2slab.org`, truy cập 2026-12-21):
  - Dashboard **`env-embedded`**: `https://c7.hust-2slab.org/dashboards/f1dc4900-fd51-11f1-b87c-5dd91eb4253b`
  - Alias `EnvNodes`: Device name starts with `Node-0` (multiple entities).
  - 5 widget: `BME680 Multi-Sensor`, `Node Status & Alarms`, `Temperature, Humidity & CO2 Trends`, `Particulate Matter Trends (ZH03B)`, `Environmental Sensors (SHT31 / S8 / ZH03B / BH1750 / SGP40)` — bao phủ 17 key trong `esp32_gateway/gw_proto.cpp:128-145`.
  - Devices đã tạo (`https://c7.hust-2slab.org/entities/devices`, xác nhận qua `final_step_223.png`):
    - `ESP32_Env_Gateway` (`Is gateway = true`, không còn dùng cho HTTPS per-device).
    - `Node-01` (`Is gateway = false`, Label: `Env Node 01 (STM32)`).
    - `Node-02` (`Is gateway = false`, Label: `Env Node 02 (STM32)`).
- Cấu hình & biên dịch:
  - `esp32_gateway/esp32_gateway.ino:124-155` — chọn `TB_TOKEN_NODE1`/`TB_TOKEN_NODE2` theo `node_id` và `POST https://<TB_HOST>/api/v1/<token>/telemetry`.
  - `git check-ignore -v esp32_gateway/secrets.h` → `.gitignore:2:esp32_gateway/secrets.h`.
  - `arduino-cli compile --fqbn esp32:esp32:esp32 esp32_gateway` → exit 0 (`Sketch uses 1088629 bytes (83%)`, `Global variables use 51976 bytes (15%)`).
  - `sh esp32_gateway/test/run_test.sh` → fail linker do macOS CommandLineTools SDK (`MacOSX27.0.sdk` `tapi error: unknown architecture arm64e.x1-macos`) — **UNVERIFIED** trên máy này.

## OPEN QUESTIONS / ASSUMPTIONS
- Chưa nạp firmware mới xuống ESP32 (người dùng tự nạp qua `arduino-cli upload` hoặc Arduino IDE).
- Chưa kiểm chứng dữ liệu thật hiển thị trên dashboard `env-embedded` (**UNVERIFIED** cho đến khi ESP32 gửi `HTTP 200`).
- Thiết bị `ESP32_Env_Gateway` (tạo ở bước MQTT) hiện không dùng cho luồng HTTPS `Node-01`/`Node-02`; có thể giữ hoặc xóa thủ công nếu muốn gọn danh sách thiết bị.

## FILES CHANGED
- `docs/KICAD_SCHEMATIC_SPEC.md` — tạo mới đặc tả sơ đồ nguyên lý dạng khối module cho KiCad MCP (`maylab3`).
- `esp32_gateway/secrets.h` (git-ignored) — cập nhật `TB_HOST`, `TB_TOKEN_NODE1`, `TB_TOKEN_NODE2`.
- `esp32_gateway/gw_proto.h` — đã thêm rồi xóa lại khai báo trùng `telemetry_to_json_flat` (giữ nguyên đúng 1 khai báo).
- `report.md` — cập nhật báo cáo kết quả.
