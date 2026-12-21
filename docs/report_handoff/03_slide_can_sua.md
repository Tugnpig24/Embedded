# 03. Slide Google cần sửa (đối chiếu ngày 2026-12-22)

Presentation: `1nwcPGyU2Hwv1Po2HqK9IV9obeQdPDiV-cifJvZMQ1pE` (28 slide). Chỉ đọc được chữ; hình/sơ đồ dạng ảnh chưa xem.
Chưa sửa gì trên slide. Sửa khi có đồng ý của nhóm.

## A. Sai hoặc lỗi thời so với code

| Slide | Hiện tại | Sửa thành |
|---|---|---|
| Sơ đồ khối hệ thống (ESP32 + Server) | Nhãn `Wi-Fi / HTTP` | `Wi-Fi / HTTPS (443)` |
| Cùng slide | Hộp thứ hai `NODE 1 (ID = 2)` | `NODE 2 (ID = 2)` |
| Cùng slide | ESP32: "2 Hardware UART, Check CRC16" | Thêm: trả ACK/PONG ngay ở tầng UART; trung bình 16 s rồi mới đẩy; mỗi node một token |
| Bảng "Lựa chọn linh kiện", dòng ESP32 | `USART3 (PB10/11) • 5V` | `UART2 GPIO16/17, UART1 GPIO26/25` (PB10/11 là chân STM32) |
| Cùng bảng, dòng ESP32 | "Thu dữ liệu 2 Node, phản hồi PING, đẩy Server" | Thêm: "gửi giờ NTP xuống STM, đẩy lên server mỗi 16 s" |
| Cùng bảng, dòng màn hình | "Q1 tắt đèn nền" | Thêm: chỉnh độ sáng bằng PWM (nút PA0: 100/60/30/15 %) |
| Slide 5 "Bài toán & Mục tiêu" | `Gatewave ESP32` | `Gateway ESP32` |

## B. Mâu thuẫn cần nhóm quyết định

- Slide ghi "5 cảm biến: 2 I2C; 2 UART" và "5 ô cảm biến"; code có **6 cảm biến** (thêm BME680, 4 I2C + 2 UART) và 6 ô trên màn hình. Bảng linh kiện chỉ liệt kê 3 cảm biến I2C (SHT31, SGP40, BH1750).
  - Nếu BME680 không gắn trên mạch demo: ghi "code hỗ trợ 6, mạch demo gắn 5" và ô BME680 hiện OFFLINE.
  - Nếu có gắn: thêm hàng BME680 vào bảng, sửa "5" thành "6".
- Slide ghi STM32F103C8T6 / 64 KB: chip đọc được báo 256 KB (xem `02_`, mục 3.7).

## C. Nội dung mới nên thêm (các slide RTOS hiện gần như chỉ có tiêu đề)

1. Bảng 11 task + ưu tiên + chu kỳ (mục 3 của `01_`).
2. Chuỗi chu kỳ: đo 1 s/1 s/3 s → gói STM 4 s → ESP trung bình và đẩy 16 s; đẩy ngay khi cảnh báo đổi (mục 5 của `01_`).
3. Sơ đồ luồng dữ liệu + khung truyền CRC16 (mục 4 của `01_`).
4. Đồng bộ giờ: ESP lấy NTP, gửi trong ACK/PONG, STM hiển thị đồng hồ.
5. Cảnh báo: màn hình `ALARM!` + LED PB9; VOC chặn 60 s đầu.
6. PWM đèn nền bằng ngắt TIM4 (nói thật: kênh AF không sáng trên board này, nên chuyển sang GPIO + ngắt).
7. Kết quả thực nghiệm: 0 lỗi CRC, HTTP 200, chu kỳ đo được (mục 1 của `02_`).
8. Giới hạn và hướng phát triển: TLS, 60 s khi triển khai thật, RS485/Modbus RTU mở rộng, kiểm tra Rate-Monotonic.

## D. Slide Non-RTOS: không cần sửa
Mô tả kiến trúc khác (TIM2 1 ms, ring buffer 64 B, LED PC13, S8 hỏi mỗi 2000 ms). Chỉ kiểm lại nếu mã Non-RTOS có thay đổi (không nằm trong repo này).
