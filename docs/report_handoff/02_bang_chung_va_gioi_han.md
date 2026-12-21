# 02. Bằng chứng đã có, vấn đề đã gặp, giới hạn phải nói thật

## 1. Kết quả quan sát được (phiên ngày 2026-12-22, hai node STM + ESP32 chạy thật)

| Hạng mục | Kết quả | Nguồn |
|---|---|---|
| Lỗi truyền | `crc_err=0`, `len_err=0`, `q_drop=0` trên cả hai đường UART | log `[status]` của ESP |
| Chu kỳ DATA | Node A: các mốc 26363, 30345, 34463, 38442 ms → cách nhau ≈ 4,0 s | log ESP |
| Chu kỳ PING | ≈ 3 s mỗi node | log ESP |
| Đẩy cloud | `http_last=200`; mỗi node một lần/16 s; log `push 4 mau` (4 gói trung bình) | log ESP |
| Đẩy theo sự kiện | Đã thấy `push 1 mau (canh bao doi)` khi cờ cảnh báo đổi | log ESP |
| Đồng hồ | ESP `ntp=OK`, STM hiện `TIME hh:mm:ss` đúng giờ (đã xác nhận trên màn hình) | quan sát |
| Host test | ALL CHECKS PASSED | `esp32_gateway/test/` |
| Cảm biến online | Node 2: mask 59 (5/6; BME680 offline). Node 1: chỉ BH1750 | log ESP |

Chưa chụp màn hình/log để dán vào báo cáo: nên lưu một đoạn log ESP và ảnh màn hình node, ảnh dashboard ThingsBoard.

## 2. Vấn đề phần cứng/phần mềm đã gặp và cách xử lý (dùng cho mục "khó khăn")

| Vấn đề | Nguyên nhân / xử lý |
|---|---|
| ST-Link không ổn định ở 1 MHz | Hạ `adapter speed 480` |
| Màn hình đen một thời gian | BOOT0 bị kéo cao nên chip chạy bootloader hệ thống; đã nối BOOT0 xuống GND |
| PWM đèn nền bằng TIM4_CH3 (alternate function) không sáng | Chưa rõ nguyên nhân trên board này, kể cả khi ép output active. **Giải pháp:** PB8 giữ chế độ GPIO, ngắt Update/CC3 của TIM4 bật/tắt PB8 (2 kHz). Độ sáng tuyến tính, 4 mức qua nút PA0 |
| Đèn nền nhấp nháy ở mức thấp nhất | Mức 10 % với đường cong bình phương = 1 % duty ≈ 5 µs, jitter ngắt lộ ra. Đổi sang tuyến tính, mức thấp nhất 15 % |
| MQTT lên ThingsBoard thất bại (`rc=-2`) | Cổng 1883/8883 bị chặn sau Cloudflare. Chuyển sang HTTPS 443 |
| Nạp ESP32 lỗi (boot mode / serial noise) | Dây/cổng USB; cắm lại thì nạp được |
| Đọc thanh ghi qua SWD ra 0 | OpenOCD gắn vào làm nhiễu lõi; dùng log ESP và màn hình làm bằng chứng thay thế |
| Wi-Fi rớt | Mạng điện thoại tắt; bật lại thì ESP tự kết nối, không cần nạp lại |

## 3. Giới hạn cần nói thật trong báo cáo

1. **TLS dùng `setInsecure()`** (không kiểm chứng chứng chỉ server): chỉ để demo, thực tế phải ghim CA.
2. **Chu kỳ 16 s chỉ để demo.** Khuyến nghị thực tế 60 s (RESET Air Grade A ≥ 1 điểm/phút; WELL v2 ≤ 10 phút; ASHRAE 55 ≤ 5 phút). Không tuyên bố "đạt chuẩn", chỉ nói "tham chiếu".
3. **Chưa xác nhận model Senseair S8** (Residential 2 s hay Low Power 4 s) và giá trị time-out Modbus 180 ms (PDF TDE2067 là ảnh, suy từ tài liệu cùng họ).
4. **Chưa đo thời gian chạy thật (Ci) của từng task**, nên chưa kiểm tra Rate-Monotonic bằng số đo (U ≤ N(2^(1/N) − 1); bản đồ tri thức, p.174). Có thể nêu như hướng phát triển.
5. **Giới hạn ThingsBoard** (100 bản tin/s/thiết bị cloud; 10/s và 300/phút self-host mặc định) là tra cứu nhanh, chưa mở trang gốc; hệ thống chỉ ~0,06 bản tin/s/node (1 bản/16 s) nên xa giới hạn.
6. **Chưa có chế độ mô phỏng** cho node "giả lập": node 1 hiện chỉ có BH1750 thật.
7. **Ghi chú chip:** ID thiết bị đọc được là `0x10010414`, 256 KB flash (xem mục 2 của `01_`). Kiểm lại loại chip trước khi ghi "C8T6" vào báo cáo.
8. **Điểm yếu đã biết trong code** (nên nói trước hội đồng, xem `AGENTS.md` mục Known Issues): `g_latest_pkt` copy giữa task không có mutex; chỉ SHT31 có hồi phục lỗi I2C; IWDG chỉ giám sát 3 task lõi.
9. **Tài nguyên:** firmware STM32 ≈ 17 KB flash; sketch ESP32 ≈ 1,09 MB (83 % flash).
10. Một `TB_TOKEN` cũ từng hiện trong cuộc trò chuyện với agent: nên đổi token trên ThingsBoard nếu repo hoặc log được chia sẻ.
