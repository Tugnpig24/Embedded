# Report: ThingsBoard Dashboard `env-embedded` & HTTPS Setup

## SUMMARY
- Đã cập nhật và lưu dashboard **`env-embedded`** trên ThingsBoard (`https://c7.hust-2slab.org/dashboards/f1dc4900-fd51-11f1-b87c-5dd91eb4253b`) theo lưới 24 cột 6 hàng (`1920×1080`, không tràn ngang).
- Đã thêm bảng ngang **`All Nodes Telemetry (Click Node-01 or Node-02 to Update KPI Cards)`** ở Hàng 6 hiển thị đủ 14 cột dữ liệu cho cả `Node-01` và `Node-02`.
- Đã thêm alias **`SelectedNode`** (`Entity from dashboard state`, mặc định **`Node-02`**) và action `On row click` trên cả bảng `All Nodes Telemetry` lẫn `Node Status & Alarms` — nhấn chọn hàng `Node-01` hoặc `Node-02` sẽ đổi ngay cả 6 thẻ KPI trên đầu (kèm tên node `· Node-01` / `· Node-02`).
- Đã tách riêng biểu đồ **CO₂**, **Light (`lux`)**, **VOC Raw (`voc_raw`)**, và đổi màu 4 cột alarm (`ALARM` nền đỏ `#D32F2F`, `OK` nền xanh nhạt `#E8F5E9`).

## EVIDENCE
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
- `esp32_gateway/secrets.h` (git-ignored) — cập nhật `TB_HOST`, `TB_TOKEN_NODE1`, `TB_TOKEN_NODE2`.
- `esp32_gateway/gw_proto.h` — đã thêm rồi xóa lại khai báo trùng `telemetry_to_json_flat` (giữ nguyên đúng 1 khai báo).
- `report.md` — cập nhật báo cáo kết quả.
