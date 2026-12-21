# 04. Câu hỏi bảo vệ dễ gặp và đáp án có căn cứ

Số trang tham chiếu lấy từ `esp32_gateway/DATAFLOW.md` (bản đồ tri thức); mở đúng slide kiểm lại trước khi trích. Bộ câu hỏi bổ sung: `docs/00_De-cuong-va-On-thi/Huong-dan-Tra-cuu-cho-Project-STM32.md`.

| Câu hỏi | Trả lời ngắn |
|---|---|
| Nhiều cảm biến/node hơn thì lấy đâu ra UART? | Demo dùng mỗi node một cổng UART của ESP32 (điểm-điểm). Mở rộng: bus RS485 + master/slave kiểu Modbus RTU; thiết kế đã có sẵn chân DE/RE (PB1) và `NODE_ID` (PB15). Chưa xây vì đề tài gần nhau và chỉ demo 2 node. |
| Sao không dùng Modbus ngay? | Với 2 node đặt gần nhau, UART điểm-điểm đơn giản, ít phần cứng hơn (RS485 cần MAX485 mỗi node). Khung tự định nghĩa vẫn dùng CRC16-Modbus nên chuyển sang Modbus RTU chỉ cần đổi lớp khung. |
| Vì sao STM gửi 4 s, ESP đẩy 16 s? | Chu kỳ chậm nhất của cảm biến là BME680 3 s (Bosch Low Power), nên 4 s để mỗi gói có dữ liệu mới của mọi cảm biến. 16 s = 4 gói để lấy trung bình lọc nhiễu; đẩy ngay khi cảnh báo đổi để không trễ. Thực tế triển khai nên 60 s (RESET Air Grade A ≥ 1 điểm/phút). |
| Vì sao SGP40 phải 1 s? | Thuật toán Gas Index của Sensirion yêu cầu đúng 1 s/mẫu; làm nóng/ổn định < 60 s, nên chặn cảnh báo VOC 60 s đầu. |
| ZH03B chạy 200 ms có quá dày không? | Không: task chỉ rút byte từ ring buffer UART; cảm biến tự đẩy khung mỗi 1 s (đã bật active upload, lệnh 0x78 0x40). |
| ACK trả ở đâu, mất Wi-Fi thì sao? | ESP trả ACK/PONG ở tầng UART trước khi đẩy lên cloud, nên STM vẫn thấy gateway online khi mất Wi-Fi. Mất Wi-Fi thì bỏ gói (không giữ lại). |
| Vì sao HTTPS chứ không MQTT? | Server HUST sau Cloudflare chỉ cho 80/443; cổng MQTT 1883/8883 time-out (`rc=-2`). HTTP Device API qua 443 đã đẩy được (HTTP 200), khớp slide 7. |
| TLS có an toàn không? | Hiện `setInsecure()` (không kiểm chứng chứng chỉ): chỉ demo. Thực tế phải ghim CA gốc. |
| Làm sao biết node mất kết nối? | STM: PING mỗi 3 s, > 9 s không có PONG/ACK thì `GW:WAIT`. ESP: `taskSupervisor` đánh dấu node offline sau 9 s không có khung. Thêm IWDG ~6 s trên STM. |
| Watchdog kiểm tra gì? | `Task_Monitor` chỉ kick IWDG khi 3 task lõi (Packager, Gateway, LCD) cùng báo heartbeat trong 2 s. Điểm yếu: 6 task cảm biến chưa được giám sát. |
| Dùng gì chống tranh chấp bus I2C? | `g_i2c1_mutex` có kế thừa ưu tiên, bus I2C dùng chung cho 4 task cảm biến. |
| RTOS có đảm bảo thời hạn không? | Chưa chứng minh: chưa đo Ci của từng task nên chưa kiểm Rate-Monotonic bằng số liệu. Hướng làm: đo thời gian chạy bằng SysTick/DWT rồi áp dụng U ≤ N(2^(1/N) − 1). |
| Vì sao không dùng float / HAL? | Yêu cầu môn học (tự viết driver mức thanh ghi và kernel); số nguyên ×100 đủ chính xác cho các đại lượng đo. |
| Tại sao PWM đèn nền không dùng kênh PWM phần cứng? | Đã thử TIM4_CH3 (AF) nhưng đèn nền không sáng trên board này (chưa rõ nguyên nhân, kể cả ép output active). Chuyển sang GPIO bật/tắt bằng ngắt TIM4 (2 kHz, 4000 bước); chạy ổn, mức thấp nhất 15 % để tránh nhấp nháy do jitter ngắt. |
| Tiết kiệm năng lượng ở đâu? | Task Idle gọi `WFI`; đèn nền có thể tắt sau 60 s không thao tác (tùy chọn `SCREEN_ALWAYS_ON`, hiện đang bật để test); chu kỳ đo ở mức datasheet yêu cầu. |
| Dữ liệu cảm biến offline xử lý sao? | Không đẩy lên cloud và không kéo trung bình về 0 (đếm mẫu từng cảm biến). Màn hình hiện OFFLINE. |
| Kiểm thử thế nào? | Test trên máy cho lớp giao thức (CRC, khung giống bộ dựng STM, parser, JSON, Aggregator); trên phần cứng: 0 lỗi CRC, chu kỳ 4 s đo được, HTTP 200. |
