# Report: KiCad Schematic Spec & ThingsBoard Dashboard `env-embedded`

## SUMMARY
- Đã sắp xếp lại toàn bộ Google Slides [THIẾT KẾ HỆ THỐNG NHÚNG](https://docs.google.com/presentation/d/1nwcPGyU2Hwv1Po2HqK9IV9obeQdPDiV-cifJvZMQ1pE/edit) (**24 slide chính + `THANK YOU !` + Phụ lục thanh ghi**, ẩn slide trùng `h24250804018474bd_27_0`) theo đúng trình tự mới: Tổng quan (S04) → Hardware (S05–S07) → Non-RTOS (S08–S10) → RTOS Node (S11–S14) → Hệ thống phía sau (S15) → So sánh (S16) → Timing Diagram (S17–S18) → RTOS Analysis (S19–S20) → Kết quả thực nghiệm (S21–S23) → Kết luận (S24).
- Đã lập tài liệu chuẩn bị bảo vệ [docs/CHUAN_BI_BAO_VE.md](docs/CHUAN_BI_BAO_VE.md) gồm kịch bản thuyết trình 25 slide, kịch bản Demo 6 bước và 4 bảng Q&A (công cụ thực hiện project, các lớp thư viện thực thi, công cụ/giao thức truyền tin, và RTOS/bộ nhớ/thanh ghi). Không đưa slide demo/Q&A vào Google Slides theo yêu cầu.
- Đã đối chiếu số liệu bộ nhớ thật từ `stm32_node/build/firmware.elf`: RTOS dùng **`17.064 B` Flash** (`16,66 KB`, riêng nhân `rtos/` `~2,64 KB` `.text`) và **`7.876 B` RAM tĩnh** (`7,69 KB`, gồm `6.528 B` cho 11 stack PSP + `432 B` TCB + `352 B` Queue + `184 B` `g_diag`); tổng Flash/RAM của bản Non-RTOS cũ đánh dấu **`UNVERIFIED`** do không còn bản build cũ trong repo.
- Đã sửa trực tiếp **Slide 5** (điền `Phần cứng:`), **Slide 6** (thay khung rỗng bằng ảnh thật + kiến trúc 3 tầng), **Slide 9** (schematic KiCad dàn kín `16:9`, chữ phóng **1.94×–2.42×**), **Slide 10** (ghi chú 5 vs 6 cảm biến Non-RTOS/RTOS), **Slide 13** (căn lại ảnh khỏi đè footer & xóa `"Nh..."`), **Slide 18** (3 thẻ + giản đồ thời gian đa tầng `0..16 s`), và **Slide 21** (bỏ chữ `(giả định)` ở dòng LCD).
- Đã bổ sung **5 slide mới**: **Slide 14** (trạng thái `Blocked/Suspended`, API cơ bản & lưu đồ dọc `Task_SHT31`), **Slide 17** (Execution Trace đơn lõi `0..24 ms`, Round-Robin `5 ms`, `PIP`), **Slide 23** (4 ảnh thật mạch đang chạy & cảnh báo TFT), **Slide 24** (log UART thực tế từ `report_latex/figures/esp_log.txt` & dashboard ThingsBoard), **Slide 25** (bảng so sánh Non-RTOS vs RTOS), và **Slide 35** (phụ lục cài đặt thanh ghi bảo vệ sau `THANK YOU !`).
- Đã sửa lại 2 giản đồ thời gian **Slide 17** & **Slide 18** (`v2`) theo đúng bản chất **STM32F103 đơn lõi** (tại mọi thời điểm `t` chỉ 1 task hoặc 1 ISR giữ CPU): bỏ hộp nét đứt ở khoảng `Blocked`, khớp pixel chính xác giữa `ISR`/task và dải `CPU thực tế (1 lõi)` trên Slide 17; chuyển trục `0..16 s` thành vạch kim đánh thức và thêm ô phóng to `t = 6 s (0..8 ms)` dạng bậc thang nối tiếp không chồng lấn trên Slide 18.
- Đã tạo [docs/KICAD_SCHEMATIC_SPEC.md](docs/KICAD_SCHEMATIC_SPEC.md) đặc tả sơ đồ nguyên lý dạng khối module cho KiCad MCP (`maylab3`).
- Đã cập nhật và lưu dashboard **`env-embedded`** trên ThingsBoard (`https://c7.hust-2slab.org/dashboards/f1dc4900-fd51-11f1-b87c-5dd91eb4253b`) theo lưới 24 cột 6 hàng (`1920×1080`, không tràn ngang).
- Đã thêm bảng ngang **`All Nodes Telemetry (Click Node-01 or Node-02 to Update KPI Cards)`** ở Hàng 6 hiển thị đủ 14 cột dữ liệu cho cả `Node-01` và `Node-02`.
- Đã thêm alias **`SelectedNode`** (`Entity from dashboard state`, mặc định **`Node-02`**) và action `On row click` trên cả bảng `All Nodes Telemetry` lẫn `Node Status & Alarms` — nhấn chọn hàng `Node-01` hoặc `Node-02` sẽ đổi ngay cả 6 thẻ KPI trên đầu (kèm tên node `· Node-01` / `· Node-02`).
- Đã tách riêng biểu đồ **CO₂**, **Light (`lux`)**, **VOC Raw (`voc_raw`)**, và đổi màu 4 cột alarm (`ALARM` nền đỏ `#D32F2F`, `OK` nền xanh nhạt `#E8F5E9`).

## EVIDENCE
- Google Slides cập nhật ngày 2026-12-22 (`1nwcPGyU2Hwv1Po2HqK9IV9obeQdPDiV-cifJvZMQ1pE`, 27 slide hiển thị, 8 slide trắng ẩn bằng `skip-slide`):
  - Tài liệu bài giảng tham chiếu: `11_Operating-System-Kernel.pdf` (tr.30, 34, 36), `Ch7_FreeRTOS.pdf` (tr.14), `12_Operating-System-Scheduling.pdf` (tr.19, 27–28), `13_Operating-System-Shared-Resources.pdf` (tr.17).
  - 6 hình xuất trong `scratch/slides_v2/` (`01_hw_overview.png` → S6, `02_rtos_states_apis.png` → S14, `03_rtos_scheduling_trace.png` → S17, `04_macro_timing_16s.png` → S18, `05_demo_hardware.png` → S23, `06_demo_uart_cloud.png` → S24) đã tải thành công lên đúng từng slide; ảnh và log lấy nguyên từ `report_latex/figures/` (`hardware_setup.jpg`, `lcd_node2_alarm.jpg`, `node_closeup_front.jpg`, `node_back_wiring.jpg`, `esp_log.txt`, `tb_dashboard.png`, `tb_table.png`).
  - Kiểm chứng trực quan toàn bộ slide cập nhật qua trình duyệt (`final_step_438.png`, `final_step_460.png`, `final_step_473.png`, `final_step_490.png`): phát hiện và xóa dấu `•` lặp trên thẻ phải của **Slide 16** (`cl_d_card`) và **Slide 20** (`cl_a_card`); thứ tự filmstrip S14–S24, bảng S17, bảng S20 và giản đồ đơn lõi S18/S19 đều sạch, không tràn footer.
  - Hoàn tác toàn bộ batch đổi font `Be Vietnam Pro` về đúng snapshot `pres_full.json` (ngày 2026-12-22, `revert_batch.json`, 547 ops): do lệnh `move-element` trong `gslides` tự reset `scaleX/scaleY = 1`. Kết quả đối chiếu tự động sau hoàn tác: **0 transform mismatch, 0 text mismatch, 0 font mismatch, 0 size mismatch** (giữ nguyên phần tử mới `h50752b4024f39b9_8_0` trên Slide 10 do người dùng chỉnh tay).
  - Sửa giản đồ đơn lõi `v2` (2026-12-22, `scratch/slides_v2/fix_fig34.py`): xóa ảnh cũ `SLIDES_API1620909899_0` (S17) & `SLIDES_API128585415_0` (S18); chèn `03_rtos_scheduling_trace_v2.png` → S17 (`SLIDES_API1766980501_0`, `x=12.61, y=64.00, w=694.79, h=293.00 pt`) và `04_macro_timing_16s_v2.png` → S18 (`SLIDES_API1962577620_0`, `x=18.18, y=211.00, w=683.63, h=151.50 pt`). Kiểm chứng trực quan qua `final_step_473.png` (S18 + filmstrip S17 rõ nét, không đè footer/tiêu đề). Giá trị `Ci` trong hai giản đồ là ước lượng minh họa (chưa đo trực tiếp trên target).
- Google Slides Slide 9 (`https://docs.google.com/presentation/d/1nwcPGyU2Hwv1Po2HqK9IV9obeQdPDiV-cifJvZMQ1pE/edit#slide=id.h7ac850263035bd94_3_91`):
  - Vector PDF enhancement (`scratch/enhance_pdf.py`, `qpdf`, `pdftoppm -r 300`): tăng cỡ font `K_TEXT=1.42×`, `K_PIN=1.24×`, `K_ROT=1.32×`, bật `2 Tr` đậm và tăng độ dày nét dây (`50..72` → `118`, `100` → `148`).
  - Ghép 6 khối (`scratch/compose_slide9.py`) vào canvas `4224 × 1776 px` (`992,744 bytes`): `3A. I2C1` (`2.15×`), `2. STM32` (`2.42×`), `1. KHỐI NGUỒN` (`1.94×`), `3C. TFT` (`2.27×`), `3B. UART` (`2.21×`), `4. GATEWAY` (`1.98×`) + hộp `GHI CHÚ KẾT NỐI CHÍNH`.
  - Xóa ảnh cũ `SLIDES_API1463679935_0` và chèn ảnh mới `SLIDES_API243608897_0` (`x=8.21, y=68.00, w=703.57, h=296.00 pt`, ratio `2.3769`).
  - Kiểm tra hiển thị thực tế qua screenshot Slide 9 (`final_step_430.png`): dàn kín cân đối ngang `16:9`, không đè thanh tiêu đề phụ hay footer HUST.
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
- `docs/CHUAN_BI_BAO_VE.md` — tạo mới kịch bản thuyết trình theo thứ tự slide mới, checklist Demo 6 bước và 4 bảng Q&A bảo vệ.
