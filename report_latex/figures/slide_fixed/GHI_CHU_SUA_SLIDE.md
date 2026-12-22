# Hình thay thế cho slide nhóm (đã đối chiếu với mã nguồn)

| Slide | Thay bằng | Lỗi trong hình cũ |
|---|---|---|
| 17 | slide17_lap_lich.png | Hộp "Blocked" nét đứt trông như nhiều task chạy chồng nhau (chỉ có một CPU); "UART RX -> T5 cắt ngang T10_LCD" sai (ISR chỉ đẩy byte vào ring buffer, T5 chạy theo chu kỳ 200 ms); thiếu S8 giữ CPU 6,3 ms; mutex I2C "~1 ms" thực ra giao dịch 0,4-2 ms; ô Round-Robin vẽ 5 ms/lát cho T1-T4 nhưng thực tế các task I2C ngủ ngay nên không xảy ra |
| 18 | slide18_thoi_gian_da_tang.png | Thanh "Trung bình 4 gói -> HTTP 200" kéo dài 5-11 s vô nghĩa (POST là tức thời); "cảnh báo đổi -> POST ngay" vẽ giữa hai gói DATA (thực tế đẩy khi gói DATA mang cờ mới tới); không có POST lúc gói đầu tiên; các ô vuông cảm biến cùng cột như chạy song song |
| 13 | slide13_chuyen_ngu_canh.png | Bước 1 ghi "hết nhịp SysTick 1 ms" là đặt PendSV; thực tế chỉ đặt khi có task hết hạn chờ hoặc tick chia hết cho 5 (hoặc lệnh đồng bộ), và bị hoãn khi đang sched_lock; bước 3 thiếu quy tắc quét từ id kế tiếp |

## Slide 21 (bảng, không phải hình) cần sửa số
- ZH03B + S8: "~1 ms, ~0,1 %" -> S8 gửi 8 byte bằng polling TXE ~6,3 ms mỗi 2 s (~0,31 %), ZH03B <0,1 ms mỗi 200 ms.
- BME680: "~1,7 ms, ~0,06 %" -> ~3,9 ms (5 lần ghi + đọc 18 byte), ~0,13 %.
- Gateway: "3,3 + 0,8 ms" -> 3,3 + 1,0 ms (PING 12 byte).
- Ô bên phải: "Gateway polling ~3,3 ms: task thấp hơn trễ tối đa ~3,3 ms" -> trễ tối đa là ~6,3 ms (S8); "Mutex I2C chờ tối đa 1 giao dịch (~1-2 ms)" -> BME680 giữ mutex qua 5 lần ghi liên tiếp (~1,8 ms).
- Tổng ~8-10 % vẫn đúng.

Slide 10-12 (bản non-RTOS) khớp với mã trong commit c044b36; riêng slide 11 chưa vẽ nhánh BME680 (state >= 3) nên chưa đầy đủ.
Nguồn sinh hình: report_latex/sim/slide_figs.py, sim/sched_trace.py (thời gian CPU suy từ tốc độ bit, chưa đo bằng DWT).
