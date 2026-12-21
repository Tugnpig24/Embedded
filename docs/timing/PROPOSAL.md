# Phương án chu kỳ đo và chu kỳ đẩy dữ liệu (đã áp dụng mục 3 và mục 4.1, 4.2, 4.4; mục 4.3 chưa làm)

Nguồn: tra cứu bằng Gemini (agy) 2 việc `timing-R1` (datasheet 6 cảm biến, 47 dòng) và `timing-R2` (chuẩn/khuyến cáo, 23 dòng, mới xong chủ đề A và B),
kèm kiểm chứng của Claude đối chiếu với code. Bằng chứng gốc nằm trong `sensor_timing_sources.csv` và `guidance_sources.csv` (có URL + trích dẫn).
Ràng buộc: giữ nguyên cấu trúc RTOS hiện tại (mỗi cảm biến một task chu kỳ `rtos_delay_until`, queue, event flag, IWDG).

## 1. Ba tầng "chu kỳ" cần phân biệt
| Tầng | Hiện tại | Quyết định dựa vào |
|---|---|---|
| Lấy mẫu cảm biến (task STM) | 200 ms – 2000 ms tùy cảm biến | Datasheet: thời gian chuyển đổi, thời gian đáp ứng, tự nóng, yêu cầu thuật toán |
| Gói dữ liệu STM -> ESP32 (Task_Packager) | 2000 ms (đã đổi 4000 ms) | Cần cho tươi dữ liệu cục bộ và phát hiện mất liên kết (timeout 9 s) |
| Đẩy lên cloud (ESP32 -> ThingsBoard) | mỗi gói (~2 s) (đã đổi 16 s, trung bình 4 gói) | Chuẩn giám sát chất lượng không khí trong nhà + giới hạn nền tảng |

## 2. Chu kỳ lấy mẫu từng cảm biến (so với datasheet)
| Cảm biến | Hiện tại | Datasheet nói gì | Đề xuất |
|---|---|---|---|
| SHT31 | 1000 ms (+20 ms) | tau63 độ ẩm 8 s, nhiệt độ >2 s; chuyển đổi tối đa ~15 ms; chu kỳ thấp để tránh tự nóng | Giữ 1000 ms |
| SGP40 | 1000 ms (+35 ms) | Thuật toán Gas Index yêu cầu đúng 1 s/mẫu; sáng chuyển đổi <=30 ms; làm nóng/ổn định <60 s sau bật | Giữ 1000 ms (BẮT BUỘC); thêm: bỏ qua cảnh báo VOC trong 60 s đầu |
| BME680 | 2000 ms (+180 ms) | Bosch LP = 3 s, ULP = 300 s; chế độ 1 Hz chỉ dùng ngắn hạn do dòng ~12 mA và tự nóng | Đổi 3000 ms (một hằng số). Lưu ý: dự án đọc gas thô, không dùng BSEC, nên 2000 ms không "sai", đổi để nhất quán với Bosch và bớt tự nóng |
| BH1750 | 1000 ms (+180 ms) | chuyển đổi H-res 120 ms typ / 180 ms max | Giữ 1000 ms |
| ZH03B | 200 ms | Cảm biến tự đẩy khung mỗi 1 s (đã bật chế độ active upload, lệnh 0x78 0x40); T90 <45 s, ổn định 30 s | Giữ 200 ms: task chỉ rút byte từ ring buffer UART, không hỏi cảm biến nên không "lấy mẫu dày". (Kết luận ban đầu của Gemini rằng đây là xung đột là SAI sau khi đọc code) |
| Senseair S8 | 2000 ms (+80 ms chờ) | Nội bộ đo 2 s (Residential) hoặc 4 s (LP); T90 ~2 phút; response time-out Modbus tối đa 180 ms (tài liệu họ Senseair, S8 gián tiếp) | Giữ 2000 ms; tùy chọn đổi chờ cố định 80 ms thành thăm dò tới 180 ms. Cần xác nhận model (Residential hay LP) |

## 3. Chu kỳ đẩy dữ liệu
Khuyến nghị từ chuẩn (`guidance_sources.csv`): RESET Air Grade A ghi dữ liệu >= 1 lần/phút, Grade B mỗi 5 phút; WELL v2 <= 10 phút (PM, CO2); ASHRAE 55 chu kỳ đo nhiệt-ẩm <= 5 phút;
EPA/JRC thường lấy trung bình 1 phút - 1 giờ cho cảm biến giá rẻ; WHO dùng trung bình 24 h cho PM.
Giới hạn nền tảng ThingsBoard (tra cứu nhanh, chưa mở trang gốc): cloud mỗi thiết bị tối đa 100 bản tin telemetry/s; self-host mặc định 10 bản tin/s, 300/phút/thiết bị. Dự án đang ở ~0,5 bản tin/s/node nên rất xa giới hạn.

Đề xuất ban đầu (STM 2 s, cửa sổ 10 s). **Đã áp dụng với số khác: STM 4 s, cloud 16 s** (BME680 đổi 3 s nên gói 2 s lệch nhịp):
- ESP32 lấy trung bình cửa sổ (đang dùng 16 s = 4 khung) rồi đẩy một lần; riêng khi cờ cảnh báo đổi trạng thái thì đẩy ngay (event-triggered).
- Hằng số `CLOUD_PUSH_MS` (đang đặt 16 000 ms khi demo). Khi triển khai thật đặt 60 000 ms theo RESET Grade A.
- Lập luận khi báo cáo: đo dày (1-2 s) để lọc nhiễu và phát hiện nhanh, báo cáo thưa (1 phút ở triển khai thật) theo chuẩn, cảnh báo thì đẩy ngay.

## 4. Thay đổi nhỏ, không đụng cấu trúc RTOS (đều tùy chọn)
1. `Task_BME680`: `rtos_delay_until(&last_wake, 2000U)` -> `3000U` (một hằng số).
2. Chặn cảnh báo VOC trong 60 s đầu sau khởi động (một cờ so với `rtos_now()`).
3. `Task_SenseAir`: thay `rtos_delay(80)` bằng thăm dò tới 180 ms (nếu muốn bám đúng tài liệu).
4. ESP32: trung bình cửa sổ + đẩy theo sự kiện + `CLOUD_PUSH_MS`.

## 5. Còn chưa kiểm chứng
- Model S8 (PSP103 Residential hay PSP126 LP) chưa xác nhận trên mạch.
- Giá trị 180 ms của S8 chưa mở được PDF TDE2067 (PDF dạng ảnh); suy từ tài liệu cùng hãng.
- Việc `timing-R2` chủ đề C (ThingsBoard) hết thời gian; phần C ở trên là Claude tra nhanh, cần mở trang gốc trước khi đưa vào báo cáo.
- Chưa đo thời gian chạy thật (Ci) của từng task để kiểm tra Rate Monotonic (U < N(2^(1/N)-1), p.174 trong bản đồ tri thức).
