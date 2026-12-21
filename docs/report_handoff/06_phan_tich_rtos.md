# 06. Phân tích RTOS hiện tại (kernel tự viết, `stm32_node/rtos/`)

Căn cứ: đọc `rtos.h`, `rtos_kernel.c`, `rtos_port.s`, bảng task trong `main.c`, và log chạy thật ngày 2026-12-22.
Kernel không đổi từ commit đầu (`0f633bc`). Các con số **đo được** và **ước lượng** được đánh dấu riêng; chưa có số đo thời gian chạy của từng task (xem mục 7).

## 1. Cơ chế kernel

| Hạng mục | Cách làm trong code | Nhận xét |
|---|---|---|
| Lập lịch | Preemptive theo mức ưu tiên cố định (số lớn chạy trước). `rtos_select_next_task()` duyệt vòng từ task kế tiếp, chọn task READY có ưu tiên cao nhất; bằng nhau thì xoay vòng | Độ phức tạp O(N), N = 11, chấp nhận được |
| Tick | SysTick 1 ms (RVR = 7999 @ 8 MHz HSI). Mỗi tick duyệt mọi task, đánh thức task hết hạn delay/timeout | O(N) mỗi ms |
| Round-robin | Cứ 5 ms (`now % 5 == 0`) kích PendSV để chia lát cho task cùng mức | Chỉ có tác dụng giữa các task cùng ưu tiên |
| Đổi ngữ cảnh | PendSV (ưu tiên thấp nhất 0xFF) lưu/khôi phục R4-R11 trên PSP, phần cứng tự lưu R0-R3, R12, LR, PC, xPSR. SVC khởi động task đầu | Đúng mô hình Cortex-M3 (khớp `Ch6/Ch7`, `Cortex-M-Architecture`) |
| Delay | `rtos_delay(ms)` tuyệt đối, `rtos_delay_until()` chu kỳ không trôi (drift-free) | Nếu một vòng chạy quá chu kỳ, `delay_until` không ngủ và đuổi kịp (có thể chạy dồn) |
| Mutex | Có kế thừa ưu tiên: người giữ được nâng lên ưu tiên của người chờ; nhả thì về `base_prio`; đánh thức người chờ ưu tiên cao nhất | Kế thừa 1 cấp, không bắc cầu; đủ vì chỉ có 1 mutex (`g_i2c1_mutex`) |
| Event flags | Nhóm 32 bit, chờ `ANY/ALL`, tùy chọn xóa khi thoát, có timeout | Dùng: `g_sensor_events`, `g_hb_events`, `g_sys_events` |
| Queue | Vòng, kích thước phần tử cố định, send/recv có timeout, đánh thức 1 task chờ | Dùng: `g_q_monitor`, `g_q_gateway` (4 gói mỗi hàng đợi) |
| Vùng găng | `crit_enter/exit` bằng PRIMASK (tắt hết ngắt) | Ngắn, nhưng SysTick và `mutex_unlock` duyệt O(N) trong vùng này |
| Idle | `WFI` liên tục, SLEEPDEEP = 0 (ngoại vi vẫn chạy) | Tiết kiệm điện mức Sleep; đếm `idle_wfi_count` để chẩn đoán |
| Giám sát | IWDG ~6 s; `Task_Monitor` kick mỗi 2 s khi 3 task lõi báo heartbeat | Sensor task chưa được giám sát |

## 2. Mô hình task và luồng phụ thuộc

```
T1 SHT31 ┐
T2 SGP40 ├─(I2C, g_i2c1_mutex)─┐
T3 BME680│                     ├─ g_sensor_events ─▶ T7 Packager ─┬─ g_q_monitor ─▶ T8 Monitor (alarm, LED PB9, nút PA0, IWDG)
T4 BH1750┘                     │                                  ├─ g_q_gateway ─▶ T9 Gateway ─▶ USART3 ─▶ ESP32
T5 ZH03B (UART2, ring buffer) ─┤                                  └─ g_sys_events(LCD_REFRESH) ─▶ T10 LCD (SPI+DMA)
T6 SenseAir (UART1, hỏi-đáp) ──┘
```
Ưu tiên: Monitor và Gateway = 5 (phản ứng/truyền thông), ZH03B và S8 = 4 (UART có hạn nhận), 4 cảm biến I2C và Packager = 3, LCD = 2 (hiển thị là việc thấp nhất), Idle = 0.
Cách chia này đúng nguyên tắc Rate-Monotonic nới lỏng: việc cần phản ứng nhanh/liên quan truyền thông ưu tiên cao, hiển thị ưu tiên thấp.

## 3. Phân tích thời gian (phần lớn là ước lượng)

### 3.1. Đo được (log ESP, 2026-12-22)
| Đại lượng | Giá trị đo |
|---|---|
| Khoảng cách gói DATA từ node A | 3,98 s / 4,12 s / 3,98 s ⇒ ≈ 4,0 s (đúng cấu hình ≥ 4000 ms) |
| Khoảng cách PING | ≈ 3 s |
| Lỗi truyền | 0 lỗi CRC, 0 lỗi độ dài, 0 gói rớt hàng đợi |
| Thời gian phát 1 khung DATA 38 B @115200 | ≈ 3,3 ms (tính từ tốc độ baud, polling) |

### 3.2. Ước lượng CPU (giả định ghi rõ, **chưa đo**)
Giả định: I2C bit-bang ~80 kHz ≈ 112 µs/byte (9 bit × 12,5 µs), CPU bận suốt giao dịch.

| Nguồn tải | Ước lượng thời gian CPU | Chu kỳ | Tải |
|---|---|---|---|
| SHT31 (~9 byte I2C) | ~1,0 ms | 1000 ms | ~0,10 % |
| SGP40 (~11 byte) | ~1,3 ms | 1000 ms | ~0,13 % |
| BH1750 (~5 byte) | ~0,6 ms | 1000 ms | ~0,06 % |
| BME680 (~15 byte) | ~1,7 ms | 3000 ms | ~0,06 % |
| ZH03B (rút byte) | < 0,1 ms | 200 ms | < 0,05 % |
| S8 (gửi 8 B, nhận 7 B) | ~1 ms | 2000 ms | ~0,05 % |
| Gateway: phát DATA + PING | 3,3 ms + 0,8 ms | 4 s / 3 s | ~0,1 % |
| SysTick duyệt 11 TCB | ~15-25 µs | 1 ms | ~2 % |
| Ngắt TIM4 (PWM đèn nền, 2 × 2 kHz) | ~60 chu kỳ × 4000/s | liên tục | ~3 % |
| LCD refresh (SPI 4 MHz + DMA) | **chưa biết**, giả sử 20-40 ms | 1000 ms | ~2-4 % |

Tổng ≈ 8-10 % CPU; Idle `WFI` chiếm phần còn lại. Với 11 task, giới hạn Liu-Layland U ≤ N(2^(1/N) − 1) ≈ 0,715; tải ước lượng thấp hơn nhiều lần, nên về nguyên tắc lịch khả thi dù ước lượng sai gấp vài lần.
**Điểm cần đo thật:** thời gian một lần refresh LCD và thời gian phát khung (hai việc dài nhất), vì chúng quyết định thời gian chặn của task ưu tiên thấp hơn.

### 3.3. Thời gian chặn (blocking) và phản ứng
- `Task_Gateway` (ưu tiên 5) phát khung bằng polling ≈ 3,3 ms; trong lúc đó các task ưu tiên thấp hơn bị trì hoãn tối đa ~3,3 ms. Với ZH03B (hạn: rút 24-32 byte trong khoảng 64 B ring buffer ≈ 66 ms @9600) thì còn dư lớn.
- Bus I2C dùng chung: task cảm biến chờ tối đa thời gian một giao dịch (~1-2 ms) nhờ mutex; kế thừa ưu tiên chặn đảo ngược ưu tiên (LCD không giữ mutex nên không gây đảo).
- Độ trễ cảnh báo: cảm biến (≤ 3 s) + Packager (≤ ~4,5 s) + ESP đẩy ngay khi cờ đổi ⇒ cỡ vài giây, tối đa ~8 s. Dữ liệu thường: tối đa ~23 s (3 + 4 + 16).
- Watchdog: IWDG ~6 s, kick mỗi 2 s ⇒ dư 3 lần chu kỳ kiểm tra.

## 4. Điểm mạnh (nêu trong báo cáo)
1. Kernel nhỏ (~500 dòng C + 57 dòng assembly), viết hoàn toàn tay, không HAL/CMSIS, đủ: lập lịch ưu tiên, round-robin, mutex kế thừa ưu tiên, event flags, queue, khóa scheduler, idle tiết kiệm điện.
2. Kernel không phải sửa từ commit đầu dù thêm PWM, đồng hồ, LED, đổi chu kỳ: ranh giới kernel/ứng dụng rõ.
3. Giữ liên kết lỏng giữa tầng đo và tầng truyền: cảm biến → event → Packager → queue → Gateway.
4. Có giám sát sống (IWDG + heartbeat) và đường chẩn đoán `g_diag` (`read_rtos.py`).
5. Mỗi cảm biến một task chu kỳ bám datasheet (SGP40 đúng 1 s; BME680 3 s); đã đối chiếu có bằng chứng (`docs/timing/`).

## 5. Điểm yếu và rủi ro đã nhận diện

| # | Vấn đề | Hậu quả | Giảm thiểu |
|---|---|---|---|
| 1 | Không phát hiện tràn stack, chưa đo mức dùng stack (128-256 từ/task) | Tràn stack làm hỏng bộ nhớ âm thầm | Tô màu stack (canary) và đọc mức dùng cao nhất qua `g_diag` |
| 2 | Chưa đo Ci của từng task nên chưa có phân tích RM bằng số đo | Không chứng minh được "đảm bảo thời hạn" | Đo bằng DWT_CYCCNT/SysTick quanh thân task (mục 7) |
| 3 | Kế thừa ưu tiên chỉ 1 cấp, nhả mutex đặt lại `base_prio` | Sai nếu sau này có nhiều mutex lồng nhau | Đủ cho hiện tại (1 mutex); nêu như giới hạn |
| 4 | `g_latest_pkt` sao chép giữa Packager và LCD không có mutex | Có thể thấy gói nửa cũ nửa mới trên màn hình (không ảnh hưởng dữ liệu gửi đi) | Bọc bằng `rtos_sched_lock/unlock` khi sao chép |
| 5 | IWDG chỉ giám sát Packager, Gateway, LCD | Task cảm biến treo mà hệ thống vẫn "sống" | Thêm bit heartbeat cảm biến vào mặt nạ kiểm tra |
| 6 | Chỉ SHT31 có hồi phục lỗi I2C | SGP40/BME680 lỗi bus không tự hồi phục | Nhân rộng cơ chế 3 lần lỗi → recover + re-probe |
| 7 | SysTick và `mutex_unlock` duyệt O(N) trong vùng tắt ngắt | Tăng độ trễ ngắt khi N lớn | N = 11 nên nhỏ; mở rộng thì dùng danh sách có thứ tự |
| 8 | `delay_until` đuổi kịp (chạy dồn) khi quá hạn | Có thể tạo cụm chạy liên tiếp | Quan sát qua `task_runs`; hiện không xảy ra do tải thấp |
| 9 | Bộ đếm 32 bit tràn sau 49,7 ngày (VOC gate 60 s dùng `rtos_now() >= 60000`) | Cổng 60 s đóng lại ~1 lần sau 49 ngày | Không đáng kể cho demo; ghi chú |
| 10 | PWM đèn nền bằng ngắt TIM4 chiếm ~3 % CPU và có jitter | Nhấp nháy ở duty rất thấp (đã nâng mức thấp nhất lên 15 %) | Sau này dùng đầu ra PWM phần cứng (cần tìm lý do kênh AF không sáng trên board) |

## 6. Đối chiếu lý thuyết môn học (tra từ `esp32_gateway/DATAFLOW.md` và bản đồ tri thức; kiểm lại số trang trước khi trích)
- Mutex + kế thừa ưu tiên, đảo ngược ưu tiên: `13_Operating-System-Shared-Resources.pdf`.
- Event flags, queue: `Ch7_FreeRTOS.pdf` p.148-161; `RTOS_Basics_Queue.pdf`; `Use_of_Queue.pdf`.
- Lập lịch RM/EDF, điều kiện khả thi: `12_Operating-System-Scheduling.pdf` và bản đồ tri thức (RM, p.174 trong bản ghi).
- Watchdog, timeout: `WD-and-Multi-Processor-Systems_I.pptx` p.22-46.
- Cortex-M3 (PendSV, SVC, SysTick): `Cortex-M-Architecture.pdf`, `03/01 Cortex-M3 deep dive`.

## 7. Việc nên làm để đóng các khoảng trống (theo mức ưu tiên)
1. **Đo Ci thật** (một giờ làm việc): bật DWT_CYCCNT, ghi chu kỳ vào đầu/cuối thân mỗi task, lưu max vào trường mới ở cuối `RtosDiag_t` (không đổi thứ tự trường cũ; cập nhật `read_rtos.py`), rồi tính U và kiểm RM. Có số này thì phần "kiểm chứng thời gian thực" trong báo cáo mới có bằng chứng.
2. **Đo mức dùng stack** bằng canary: trả lời được "stack có đủ không".
3. Bọc sao chép `g_latest_pkt` và mở rộng giám sát IWDG (hai sửa nhỏ, rủi ro thấp).
4. Nếu không đủ thời gian: nêu thẳng ở mục giới hạn rằng phân tích hiện chỉ là ước lượng, kèm phương pháp đo đã chuẩn bị.

## 8. Câu nói an toàn khi trình bày
"Kernel hỗ trợ lập lịch ưu tiên preemptive, mutex kế thừa ưu tiên, event flags và queue. Tải CPU ước lượng dưới 10 % với giả định đã nêu; chu kỳ gói DATA đo được 4,0 s và 0 lỗi CRC. Phân tích Rate-Monotonic bằng số đo thực là bước tiếp theo."
