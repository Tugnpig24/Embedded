# Việc cần người dùng bổ sung (Claude không tự lấy được)

Đặt file vào `report_latex/figures/` (hoặc `datasheets/`) đúng tên dưới đây; báo lại để Claude chèn và viết chú thích.
**Không chụp lộ** token ThingsBoard, mật khẩu Wi-Fi (`esp32_gateway/secrets.h`): che hoặc cắt khỏi ảnh.

## Ảnh và log (chương 5, 6)
| File | Nội dung cần chụp | Dùng ở |
|---|---|---|
| `lcd_node1.jpg`, `lcd_node2.jpg` | Màn hình từng node: tiêu đề NODE-n, `GW:OK`, 6 thẻ có số, `TIME hh:mm:ss`, `NORMAL` | Ch.4 (màn hình), Ch.6 |
| `lcd_alarm.jpg` | Một node ở trạng thái `ALARM!` (LED PB9 sáng nếu chụp được) | Ch.4, Ch.6 |
| `hardware_setup.jpg` | Toàn cảnh: 2 node STM32 + ESP32 + dây UART chéo + nguồn | Ch.3, Ch.6 |
| `node_closeup.jpg` | Cận cảnh một node: các cảm biến và cách đấu dây | Ch.3 |
| `esp_log.txt` | (Tùy chọn, hiện đã có log mô phỏng) nếu muốn log thật thì **copy chữ** từ serial monitor ESP32, đoạn có `[status]` với `crc_err=0 len_err=0 q_drop=0 http_last=200`, `ntp=OK`, `push 4 mau`, và một dòng `push 1 mau (canh bao doi)` | Ch.5, Ch.6 |
| `tb_dashboard.png` | Dashboard `env-embedded` toàn màn hình, có số liệu thật của cả hai node | Ch.5 |
| `tb_table.png` | Bảng `All Nodes Telemetry` (14 cột) | Ch.5 |
| `kicad_schematic.pdf` | Sơ đồ nguyên lý KiCad (từ bạn Đức), nếu có thêm ảnh layout PCB thì `kicad_pcb.png` | Ch.3 |

## Số đo cần chạy trên phần cứng (Ch.4 và Ch.6)
1. **Thời gian chạy thật `C_i` của từng task** và thời gian làm mới LCD (DWT_CYCCNT). Cần sửa firmware và nạp lại; Claude có thể viết bản vá nếu bạn đồng ý (sẽ thêm trường vào cuối `RtosDiag_t`, cập nhật `read_rtos.py`), bạn nạp rồi dán kết quả `make read`.
2. **Mức dùng stack** từng task (nếu làm canary).

## Thông tin chỉ bạn biết
- ~~Loại chip thật~~: đã chốt theo ID ST-Link (`0x10010414`, 256 KB flash, nhóm mật độ cao).
- ~~Model Senseair S8~~ đã xác nhận: S8 LP 004-0-0053 (PSP0126 + TDE2067). Còn thiếu: tải tay **datasheet Winsen ZH03B** vào `datasheets/zh03b_winsen.pdf`.
- ~~Phân công từng thành viên~~: đã điền (Ch.1, Bảng 1.1).
- Trường/khoa ghi trên bìa (đang điền tạm).

## Log ESP32
`figures/esp_log.txt` hiện là log **mô phỏng gateway** sinh bởi `sim/gateway_sim.cpp` (mã `gw_proto.cpp` thật, POST giả lập 200). Tạo lại: `cd sim && c++ -std=c++11 -I../../esp32_gateway gateway_sim.cpp ../../esp32_gateway/gw_proto.cpp -o gateway_sim && ./gateway_sim > ../figures/esp_log.txt` (macOS có thể cần `SDKROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk`). Nếu sau này có log serial thật, thay file này và sửa đoạn mô tả + caption ở mục `sec:log` (Ch.6). Log cũ (bản MQTT) ở `figures/esp_log_old_mqtt.txt`, không dùng trong báo cáo.
