# Tổng hợp Kiến thức Trọng tâm & Chiến lược Ôn thi Môn Thiết kế Hệ thống Nhúng (HUST)

> **Tham chiếu đề cương:** [De-cuong-CTDT-KTDK-TDH_EE4251-EE4401.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/00_De-cuong-va-On-thi/De-cuong-CTDT-KTDK-TDH_EE4251-EE4401.pdf)  
> - **EE4251 – Thiết kế hệ thống nhúng (tr. 49):** Cấu trúc phần cứng/phần mềm hệ nhúng, lập trình C nhúng, thiết kế với ARM & FreeRTOS.  
> - **EE4401 – Thiết kế hệ điều khiển nhúng (tr. 47):** Độ tin cậy phần cứng (Watchdog, nguồn, bảo vệ), vi điều khiển & ngoại vi, kiến trúc phần mềm nhúng dựa trên FSM và RTOS.

---

## Phần 1. Tổng quan & Chỉ số Thiết kế (Design Metrics)

*Tài liệu gốc:* [Thiet-ke-he-thong-nhung_VN.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Thiet-ke-he-thong-nhung_VN.pdf) (Chương 1) & [Ch1_Gioi-thieu-chung-ve-he-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/01_Tong-quan-va-Phuong-phap-Thiet-ke/Ch1_Gioi-thieu-chung-ve-he-nhung.pptx).

### 1.1. Đặc trưng của Hệ thống Nhúng
- Thực hiện **một/một nhóm chức năng chuyên biệt** (Single-functioned), ràng buộc chặt chẽ (Tightly constrained) về giá thành, kích thước, công suất tiêu thụ và thời gian thực (Real-time / Reactive).
- Có 3 thành phần phần cứng cốt lõi: **Bộ xử lý đa dụng (GPP)** hoặc **Bộ xử lý chuyên dụng (SPP)** hoặc **ASIP**, cùng **Bộ nhớ** và **Ngoại vi**.

### 1.2. Công thức Tính Chi phí & Chọn Công nghệ IC (Dạng bài tập hay thi)
- **Chi phí không lặp lại (NRE cost):** Chi phí thiết kế, chế tạo mặt nạ (mask), kiểm thử mẫu một lần duy nhất.
- **Chi phí đơn vị (Unit cost):** Chi phí linh kiện/sản xuất cho mỗi sản phẩm.
- Tổng chi phí và chi phí trung bình trên 1 sản phẩm khi sản xuất $N$ chiếc:

$$\text{Total Cost} = \text{NRE} + \text{Unit Cost} \times N$$

$$\text{Per-product Cost} = \text{Unit Cost} + \frac{\text{NRE}}{N}$$

- **Nguyên tắc chọn công nghệ (MCU / FPGA / Gate Array / Full-Custom ASIC):**
  - Sản lượng nhỏ: chọn NRE thấp (MCU/FPGA) dù Unit Cost cao.
  - Sản lượng rất lớn: chấp nhận NRE cao (ASIC) để kéo Unit Cost xuống thấp. Điểm hòa vốn giữa phương án A và B: $N^* = \frac{\text{NRE}_B - \text{NRE}_A}{\text{Unit}_A - \text{Unit}_B}$.

### 1.3. Tổn thất Doanh thu khi Trễ Thị trường (Time-to-Market)
Giả sử đường cong doanh thu có dạng tam giác cân với đỉnh doanh thu tại $t = W$ và vòng đời sản phẩm $2W$; nếu sản phẩm ra mắt trễ một khoảng $D$:

$$\text{Percentage Revenue Loss} = \frac{D(3W - D)}{2W^2} \times 100\%$$

*(Ví dụ: vòng đời $2W = 52$ tuần $\Rightarrow W = 26$ tuần, nếu trễ $D = 4$ tuần thì tổn thất $\frac{4(78-4)}{2 \times 26^2} \times 100\% \approx 21{,}9\%$)*.

---

## Phần 2. Lập trình C Nhúng & Kiến trúc Bộ xử lý

*Tài liệu gốc:* [Ch2_Lap-trinh-C-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/02_Lap-trinh-C-Nhung/Ch2_Lap-trinh-C-nhung.pptx), [Embedded-C-Language-Programming_Full.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/02_Lap-trinh-C-Nhung/Embedded-C-Language-Programming_Full.pptx), [Ch5_ARM_I.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Ch5_ARM_I.pptx), [Ch5_ARM_II.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Ch5_ARM_II.pptx).

### 2.1. Kỹ thuật Lập trình C Nhúng Bắt buộc
1. **Thao tác bit thanh ghi (Bitwise):**
   - Set bit $n$: `REG |= (1U << n);`
   - Clear bit $n$: `REG &= ~(1U << n);`
   - Toggle bit $n$: `REG ^= (1U << n);`
   - Kiểm tra bit $n$: `if (REG & (1U << n))`
2. **Từ khóa `volatile`:** Báo trình biên dịch không được cache giá trị biến vào thanh ghi CPU hay tối ưu hóa xóa phép đọc/ghi, **bắt buộc** dùng cho:
   - Thanh ghi ngoại vi ánh xạ bộ nhớ (Memory-mapped I/O: `(*(volatile uint32_t *)addr)`).
   - Biến toàn cục dùng chung giữa **ISR (ngắt)** và `main` hoặc giữa nhiều **Task RTOS**.
   - Vòng lặp chờ phần mềm (`for (volatile uint32_t i = 0; ...)`).
3. **Từ khóa `static` & `const`:**
   - `static` toàn cục/hàm: giới hạn phạm vi trong 1 file `.c` (đóng gói module). `static` cục bộ: giữ giá trị giữa các lần gọi hàm nhưng nằm ở `.data`/`.bss` chứ không nằm trên Stack.
   - `const`: đưa bảng hằng số vào **Flash/ROM** thay vì tốn **RAM**.
4. **Hàm tái nhập (Re-entrancy) & ISR:**
   - Hàm re-entrant **không** dùng biến toàn cục/`static` không được bảo vệ, chỉ dùng tham số và biến cục bộ trên Stack (hoặc phải có khóa/Mutex bảo vệ).
   - **ISR phải cực ngắn**: không gọi `printf`, không `delay` bận, chỉ đọc cờ/dữ liệu phần cứng, đẩy vào hàng đợi/set cờ rồi thoát.

### 2.2. Kiến trúc Vi xử lý (FSMD, Harvard vs Von Neumann, AVR & ARM Cortex-M3)
- **FSMD (Finite State Machine with Datapath):** Kết hợp Controller (FSM) điều khiển các tín hiệu cho Datapath (ALU, thanh ghi, mux) để tạo bộ xử lý chuyên dụng SPP.
- **Von Neumann vs Harvard:** Von Neumann dùng chung bus lệnh và dữ liệu (nghẽn cổ chai); Harvard tách riêng bus lệnh (Flash) và dữ liệu (SRAM) cho phép nạp lệnh và đọc/ghi dữ liệu song song (AVR, ARM Cortex-M3 dùng Modified Harvard).
- **ARM Cortex-M3 (Thumb-2, NVIC):**
  - Pipeline 3 tầng, tập lệnh Thumb-2 (trộn lệnh 16-bit và 32-bit tối ưu mật độ code).
  - 2 Stack Pointer: **`MSP` (Main Stack Pointer)** cho Reset/Handler/ISR và **`PSP` (Process Stack Pointer)** cho các Task ở Thread mode.
  - **NVIC**: hỗ trợ ngắt lồng nhau (Preempt priority & Sub-priority), cơ chế Tail-chaining giảm trễ chuyển ngắt xuống chỉ vài chu kỳ clock, tự động push/pop 8 thanh ghi (`xPSR, PC, LR, R12, R3..R0`) khi vào/ra ngắt.

---

## Phần 3. Ngoại vi, Bộ nhớ & Chuẩn Giao tiếp

*Tài liệu gốc:* [Thiet-ke-he-thong-nhung_VN.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Thiet-ke-he-thong-nhung_VN.pdf) (Chương 2), [SPI-va-SMBus-I2C](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/SPI-va-SMBus-I2C), [Industrial-Networks_PLC-SCADA-DCS-Modbus-CAN.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Industrial-Networks_PLC-SCADA-DCS-Modbus-CAN.pptx).

### 3.1. Bộ nhớ & Ngoại vi Cơ bản
- **Phân cấp bộ nhớ:** Thanh ghi CPU $\rightarrow$ Cache $\rightarrow$ SRAM (nhanh, đắt, không cần refresh) $\rightarrow$ DRAM (tụ điện, phải refresh) $\rightarrow$ Flash/EEPROM (bền vững khi mất điện).
- **ADC $n$-bit:** Bước lượng tử hóa (LSB) với điện áp tham chiếu $V_{\text{ref}}$: $\Delta V = \frac{V_{\text{ref}}}{2^n}$.
- **Timer / PWM / Watchdog:** Watchdog Timer (WDT) là bộ đếm phần cứng độc lập tự reset MCU nếu phần mềm treo không thực hiện *kick/refresh* đúng chu kỳ. Xem [Timeout-and-Watchdog.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/Timeout-and-Watchdog.ppt).

### 3.2. Bảng So sánh Các Chuẩn Giao tiếp Trọng tâm

| Tiêu chí | UART (RS232 / RS485) | I2C / SMBus | SPI | CAN Bus |
| :--- | :--- | :--- | :--- | :--- |
| **Số dây tín hiệu** | 2 (`TX`, `RX`; RS485 thêm chân điều khiển hướng `DE/RE`) | 2 (`SDA`, `SCL`) — **Open-drain + điện trở kéo lên (Pull-up)** | 4 (`MOSI`, `MISO`, `SCLK`, `CS/SS`) | 2 vi sai (`CAN_H`, `CAN_L`) |
| **Đồng bộ / Song công** | Không đồng bộ (cùng Baudrate), Full-duplex (RS485 Half-duplex) | Đồng bộ, Half-duplex | Đồng bộ, **Full-duplex** | Không đồng bộ (nhờ bit stuffing), Half-duplex |
| **Đánh địa chỉ** | Điểm–điểm (RS485/Modbus dùng địa chỉ gói phần mềm) | Địa chỉ **7-bit / 10-bit** + bit `R/W` | Chọn Slave qua chân `CS` riêng | Hướng thông điệp (**Message ID** + trọng tài không phá hủy) |
| **Tốc độ điển hình** | Thấp–Trung bình (9.600 bps – vài Mbps) | 100 kbps (Standard), 400 kbps (Fast), 3.4 Mbps | Cao (hàng chục MHz) | Tới 1 Mbps (chống nhiễu công nghiệp rất tốt) |
| **Cơ chế đặc biệt** | Start bit + Data + Parity + Stop bit | Bit `ACK/NACK`, Start/Stop condition, Multi-master arbitration | 4 chế độ xung clock (`CPOL`, `CPHA`) | CRC phần cứng, ưu tiên ID nhỏ thắng bus |

---

## Phần 4. Kiến trúc Phần mềm Nhúng & Mô hình Thời gian thực

*Tài liệu gốc:* [Ch3_Cau-truc-phan-mem-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/Ch3_Cau-truc-phan-mem-nhung.pptx), [10_Programming-Paradigms_TT-vs-ET.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/10_Programming-Paradigms_TT-vs-ET.pdf), [Thiet-ke-he-thong-nhung_VN.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Thiet-ke-he-thong-nhung_VN.pdf) (Chương 4).

### 4.1. Tiến hóa Kiến trúc Phần mềm Nhúng
1. **Super-loop (Round-Robin Polling):** Đơn giản, dễ đoán, không tốn RAM/OS nhưng thời gian đáp ứng (worst-case response) bằng tổng thời gian mọi tác vụ, lãng phí CPU.
2. **Foreground–Background (Round-Robin + Interrupts):** Sự kiện khẩn cấp xử lý trong ISR (Foreground), vòng lặp nền xử lý phần còn lại (Background). Cần chú ý chia sẻ dữ liệu bằng `volatile` và vùng găng.
3. **FSM & HCFSM (Statecharts):** Biểu diễn hành vi phản ứng theo trạng thái, sự kiện, điều kiện bảo vệ (guard) và hành động (action). HCFSM bổ sung phân cấp **OR-state** (giảm bùng nổ mũi tên chuyển trạng thái) và **AND-state** (đồng thời).
4. **Time-Triggered (Cyclic Executive) vs Event-Triggered (Preemptive RTOS):**
   - **WCET** (Worst-Case Execution Time) là thời gian thực thi xấu nhất $C_i$ dùng để đảm bảo deadline $D_i$.
   - Với **Cyclic Executive**, chọn chu kỳ khung chính (Major cycle) $H = \text{lcm}(T_1, T_2, \dots, T_n)$ và kích thước khung phụ (Minor frame) $f$ thỏa mãn **3 điều kiện**:
     1. $f \ge \max(C_i)$ (hoặc tách tác vụ lớn thành các phần nhỏ hơn $f$),
     2. $f$ là ước của $H$ ($H \bmod f = 0$, tức $f$ là ước của ít nhất một $T_i$ nếu cần giản lược, chuẩn xác là chia hết siêu chu kỳ $H$),
     3. Đảm bảo giữa thời điểm phát hành và deadline của mỗi tác vụ luôn có ít nhất một khung $f$ trọn vẹn:

$$2f - \gcd(T_i, f) \le D_i \quad (\forall i = 1 \dots n)$$

---

## Phần 5. Hệ điều hành Thời gian thực (RTOS) & Phân tích Lập lịch

*Tài liệu gốc:* [Ch6_Embedded-OS-and-RTOS.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch6_Embedded-OS-and-RTOS.pptx), [11_Operating-System-Kernel.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/11_Operating-System-Kernel.pdf), [12_Operating-System-Scheduling.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/12_Operating-System-Scheduling.pdf), [Ch7_FreeRTOS.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch7_FreeRTOS.pdf).

### 5.1. Task, Trạng thái & Context Switch
- **4 trạng thái chuẩn của Task:** `Running` (đang chạy), `Ready` (sẵn sàng, chờ CPU), `Blocked` (chờ delay / Mutex / Queue / Semaphore / Event), `Suspended` (bị tạm dừng tường minh).
- **TCB (Task Control Block):** Lưu con trỏ Stack (`sp`), độ ưu tiên (`priority`), trạng thái, con trỏ đối tượng đang chờ.
- **Context Switch:** Lưu toàn bộ ngữ cảnh thanh ghi CPU hiện tại vào Stack riêng của Task cũ, cập nhật `sp` vào TCB cũ, chọn TCB mới có độ ưu tiên cao nhất ở trạng thái `Ready`, nạp `sp` và pop thanh ghi của Task mới.

### 5.2. Công thức Kiểm tra Khả năng Lập lịch (Cực kỳ hay ra thi)

Cho $N$ tác vụ định kỳ độc lập $\tau_i = (C_i, T_i)$ với thời gian thực thi $C_i$, chu kỳ $T_i$ và deadline $D_i = T_i$. Định nghĩa hệ số sử dụng CPU (CPU Utilization):

$$U = \sum_{i=1}^{N} \frac{C_i}{T_i}$$

1. **EDF (Earliest Deadline First — Ưu tiên động theo deadline gần nhất):**
   - Tối ưu cho đơn bộ xử lý; điều kiện **cần và đủ** (khi $D_i = T_i$):

$$U = \sum_{i=1}^{N} \frac{C_i}{T_i} \le 1$$

2. **RM (Rate Monotonic — Ưu tiên tĩnh, chu kỳ $T_i$ càng nhỏ ưu tiên càng cao):**
   - **Điều kiện đủ Liu & Layland:**

$$U = \sum_{i=1}^{N} \frac{C_i}{T_i} \le N\left(2^{1/N} - 1\right)$$

   - Giá trị ngưỡng tra nhanh: $N=1 \Rightarrow 1{,}000$; $N=2 \Rightarrow 0{,}828$; $N=3 \Rightarrow 0{,}780$; $N=4 \Rightarrow 0{,}757$; $N=5 \Rightarrow 0{,}743$; $N \to \infty \Rightarrow \ln 2 \approx 0{,}693$.
   - *Lưu ý quan trọng khi đi thi:* Nếu $N\left(2^{1/N}-1\right) < U \le 1$, **chưa được kết luận** không lập lịch được! Phải kiểm tra thêm **Response Time Analysis (RTA)** hoặc vẽ giản đồ thời gian tại thời điểm tới hạn (critical instant — mọi task cùng phát hành tại $t=0$):

$$R_i^{(k+1)} = C_i + \sum_{j \in hp(i)} \left\lceil \frac{R_i^{(k)}}{T_j} \right\rceil C_j \quad \text{(hội tụ và } R_i \le D_i \text{ thì lập lịch được)}$$

3. **RMA khi có Thời gian Chặn Tài nguyên $B_i$ (Blocking time):**
   Xếp các task theo thứ tự ưu tiên giảm dần $1, 2, \dots, N$, task $i$ lập lịch được nếu:

$$\sum_{j=1}^{i-1} \frac{C_j}{T_j} + \frac{C_i + B_i}{T_i} \le i\left(2^{1/i} - 1\right) \quad (\forall i = 1 \dots N)$$

---

## Phần 6. Đồng bộ hóa, Tài nguyên Dùng chung & Priority Inversion

*Tài liệu gốc:* [13_Operating-System-Shared-Resources.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/13_Operating-System-Shared-Resources.pdf) & [Ch7_FreeRTOS.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch7_FreeRTOS.pdf).

1. **Vùng găng (Critical Section) & Race Condition:** Bảo vệ biến dùng chung rất ngắn bằng khóa ngắt (`taskENTER_CRITICAL()`), còn bảo vệ ngoại vi/tài nguyên tốn thời gian (I2C, SPI, UART) bằng **Mutex**.
2. **Phân biệt Semaphore vs Mutex vs Queue vs Event Flags:**
   - **Binary/Counting Semaphore:** Dùng để *báo hiệu/đồng bộ* (Task A hoặc **ISR** đánh thức Task B), **không** có khái niệm chủ sở hữu (ownership) và không chống Priority Inversion.
   - **Mutex:** Dùng để *bảo vệ tài nguyên loại trừ lẫn nhau* (mutual exclusion). Task nào khóa thì chính Task đó phải mở khóa; hỗ trợ **Priority Inheritance**. Không dùng Mutex trong ISR!
   - **Message Queue:** Truyền dữ liệu an toàn theo FIFO (copy giá trị hoặc con trỏ), tách biệt Producer và Consumer. Trong ISR bắt buộc dùng API đuôi `*FromISR`.
   - **Event Flags / Barrier:** Đồng bộ nhiều điều kiện logic (`AND` / `OR` bitmask) giữa nhiều Task.
3. **Deadlock (4 điều kiện Coffman):** Mutual Exclusion, Hold and Wait, No Preemption, Circular Wait. Chỉ cần phá 1 điều kiện (ví dụ: luôn xin các Mutex theo **cùng một thứ tự cố định**) là loại bỏ được Deadlock.
4. **Đảo ngược Độ ưu tiên (Priority Inversion):**
   - *Hiện tượng:* Task ưu tiên thấp $L$ giữ Mutex $M$, bị Task ưu tiên trung bình $M_{\text{med}}$ chiếm CPU chạy chen ngang $\Rightarrow$ Task ưu tiên cao $H$ cần Mutex $M$ bị kẹt vô thời hạn gián tiếp bởi $M_{\text{med}}$.
   - **PIP (Priority Inheritance Protocol):** Tạm nâng độ ưu tiên của $L$ lên bằng $H$ khi $H$ đang chờ $M$ của $L$. (Nhược điểm: vẫn có thể bị *chained blocking* hoặc deadlock nếu khóa lồng nhau).
   - **CPP / ICPP (Priority Ceiling Protocol):** Mỗi tài nguyên có trần ưu tiên bằng mức cao nhất của mọi task dùng nó; khi task chiếm tài nguyên, ưu tiên của nó nâng ngay lên trần đó $\Rightarrow$ chặn tối đa 1 lần và chống deadlock.

---

## Phần 7. Hệ điều khiển Nhúng Số (Digital PID)

*Tài liệu gốc:* [Thiet-ke-he-thong-nhung_VN.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Thiet-ke-he-thong-nhung_VN.pdf) (Chương 6).

- Phân biệt điều khiển **vòng hở (Open-loop)** và **vòng kín (Closed-loop)** có hồi tiếp sai lệch $e(k) = r(k) - y(k)$.
- **Rời rạc hóa PID với chu kỳ lấy mẫu $T_s$:**

$$u(k) = K_p e(k) + K_i T_s \sum_{j=0}^{k} e(j) + K_d \frac{e(k) - e(k-1)}{T_s}$$

- Lưu ý thực tế nhúng: chọn chu kỳ lấy mẫu $T_s$ ổn định bằng Timer/RTOS `vTaskDelayUntil`, chống bão hòa tích phân (*Anti-windup*), và dùng số học dấu phẩy tĩnh (fixed-point) khi MCU không có FPU (như Cortex-M3 / AVR).

---

## Phần 8. Lộ trình Ôn thi 3 Giai đoạn

### Giai đoạn 1: Nắm chắc Khung Lý thuyết (2–3 ngày)
- [ ] Đọc lượt Chương 1 $\rightarrow$ Chương 6 trong [Thiet-ke-he-thong-nhung_VN.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Thiet-ke-he-thong-nhung_VN.pdf).
- [ ] Đọc kỹ slide C nhúng & Kiến trúc phần mềm: [Ch2_Lap-trinh-C-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/02_Lap-trinh-C-Nhung/Ch2_Lap-trinh-C-nhung.pptx) và [Ch3_Cau-truc-phan-mem-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/Ch3_Cau-truc-phan-mem-nhung.pptx).

### Giai đoạn 2: Đào sâu Phần Cốt lõi Ra đề nhiều (3–4 ngày)
- [ ] Giao thức & Phần cứng: xem phần I2C/SPI/UART/CAN/Watchdog trong [SPI-va-SMBus-I2C](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/SPI-va-SMBus-I2C) và [Timeout-and-Watchdog.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/Timeout-and-Watchdog.ppt).
- [ ] Kiến trúc ARM Cortex-M3: [Ch5_ARM_I.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Ch5_ARM_I.pptx) & [Ch5_ARM_II.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Ch5_ARM_II.pptx).
- [ ] Toàn bộ chương RTOS: [Ch6_Embedded-OS-and-RTOS.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch6_Embedded-OS-and-RTOS.pptx), [12_Operating-System-Scheduling.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/12_Operating-System-Scheduling.pdf), [13_Operating-System-Shared-Resources.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/13_Operating-System-Shared-Resources.pdf) và [Ch7_FreeRTOS.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch7_FreeRTOS.pdf).

### Giai đoạn 3: Luyện Bài tập Tính toán & Đọc Code (1–2 ngày)
- [ ] Làm thuần thục 4 dạng bài tập tính toán: **NRE / Hòa vốn**, **Time-to-market Revenue Loss**, **Cyclic Executive (chọn $f$, kiểm tra $2f - \gcd(T_i, f) \le D_i$)**, và **Lập lịch RM / EDF / RMA có Blocking $B_i$ + vẽ giản đồ Gantt**.
- [ ] Đọc đoạn code C mẫu trong [Ch7_FreeRTOS.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch7_FreeRTOS.pdf) và [01_RTOS-FreeRTOS_LPC](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/01_RTOS-FreeRTOS_LPC) để làm các câu hỏi tìm lỗi race condition / Priority Inversion / sử dụng API trong ISR.
