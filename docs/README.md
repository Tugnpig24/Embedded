# Kho Tài liệu Môn Thiết kế Hệ thống Nhúng (HUST)

> **Học phần tham chiếu:** `EE4251 - Thiết kế hệ thống nhúng` & `EE4401 - Thiết kế hệ điều khiển nhúng` (Viện Điện / Trường Điện – Điện tử, Đại học Bách khoa Hà Nội).  
> **Trạng thái kho tài liệu:** Đã được chuẩn hóa và khử trùng lặp từ **435 file (1.470,11 MB)** xuống còn **276 file gốc sạch (799,26 MB)** (+ 3 file hướng dẫn Markdown), không còn file trùng MD5, không file 0-byte, không thư mục rỗng.

---

## 1. Lối tắt Nhanh theo Mục đích Sử dụng

| Mục đích | Bắt đầu từ đâu? | Tài liệu trọng tâm |
| :--- | :--- | :--- |
| **1. Học bài bản trên lớp** | Đọc theo thứ tự `01_Bai-giang-Chinh/` từ `00` đến `08` | [Thiet-ke-he-thong-nhung_VN.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Thiet-ke-he-thong-nhung_VN.pdf) + Slide từng chương `Ch1`–`Ch7` |
| **2. Làm Đồ án / Project STM32** | Đọc cẩm nang đối chiếu kiến trúc Project `../project` | [Huong-dan-Tra-cuu-cho-Project-STM32.md](file:///c:/D/20_HocTap/HUST/embedded-system/docs/00_De-cuong-va-On-thi/Huong-dan-Tra-cuu-cho-Project-STM32.md) |
| **3. Ôn thi cuối kỳ** | Đọc tổng hợp công thức, lý thuyết & checklist | [Tong-hop-Kien-thuc-va-On-thi.md](file:///c:/D/20_HocTap/HUST/embedded-system/docs/00_De-cuong-va-On-thi/Tong-hop-Kien-thuc-va-On-thi.md) |

---

## 2. Cấu trúc Thư mục Khoa học

```text
docs/
├── README.md                                  <-- Bạn đang ở đây
├── 00_De-cuong-va-On-thi/                     <-- Đề cương CTDT, Tổng hợp ôn thi & Cầu nối Project STM32
├── 01_Bai-giang-Chinh/                        <-- Giáo trình & Slide bài giảng cốt lõi (Ch0 -> Ch8)
│   ├── 00_Giao-trinh-Tong-hop/
│   ├── 01_Tong-quan-va-Phuong-phap-Thiet-ke/
│   ├── 02_Lap-trinh-C-Nhung/
│   ├── 03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/
│   ├── 04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/
│   ├── 05_Vi-dieu-khien-AVR/
│   ├── 06_Vi-dieu-khien-ARM-va-STM32/
│   ├── 07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/
│   └── 08_IoT-Platforms/
├── 02_Thuc-hanh-va-Code-mau/                  <-- Lab hướng dẫn + Mã nguồn mẫu (.zip) theo từng vi điều khiển
│   ├── 01_RTOS-FreeRTOS_LPC/
│   ├── 02_ARM-Cortex-M3_LPC1768/
│   ├── 03_ARM7_LPC2148/
│   ├── 04_AVR_ATmega32/
│   ├── 05_Arduino/
│   ├── 06_8051/
│   └── 07_PIC16F877A/
└── 03_Tai-lieu-Tham-khao-Mo-rong/             <-- Chuyên sâu Cortex-M3, tài liệu phụ AVR/8051/PIC, Robot
```

---

## 3. Danh mục Chi tiết các Tài liệu Cốt lõi

### A. `00_De-cuong-va-On-thi/` — Định hướng, Ôn thi & Project
- [De-cuong-CTDT-KTDK-TDH_EE4251-EE4401.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/00_De-cuong-va-On-thi/De-cuong-CTDT-KTDK-TDH_EE4251-EE4401.pdf) — Đề cương chương trình đào tạo Kỹ thuật Điều khiển & Tự động hóa (xem **EE4401** trang 47 và **EE4251** trang 49).
- [Tong-hop-Kien-thuc-va-On-thi.md](file:///c:/D/20_HocTap/HUST/embedded-system/docs/00_De-cuong-va-On-thi/Tong-hop-Kien-thuc-va-On-thi.md) — Hệ thống hóa 7 chuyên đề lý thuyết, toàn bộ công thức tính toán (NRE, Time-to-Market, Cyclic Executive, RMA, EDF, Priority Inversion, Digital PID) và chiến lược ôn thi 3 giai đoạn.
- [Huong-dan-Tra-cuu-cho-Project-STM32.md](file:///c:/D/20_HocTap/HUST/embedded-system/docs/00_De-cuong-va-On-thi/Huong-dan-Tra-cuu-cho-Project-STM32.md) — Ánh xạ 1-1 giữa kiến trúc RTOS + MCAL thanh ghi của đồ án tại [main.c](file:///c:/D/20_HocTap/HUST/embedded-system/project/main.c) với các tài liệu lý thuyết tương ứng + bộ câu hỏi bảo vệ đồ án.

### B. `01_Bai-giang-Chinh/` — Chuỗi Bài giảng Chính thức
1. **Giáo trình tổng hợp (`00_Giao-trinh-Tong-hop/`)**
   - [Thiet-ke-he-thong-nhung_VN.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Thiet-ke-he-thong-nhung_VN.pdf) *(266 trang — Tiếng Việt, trọng tâm số 1 để ôn thi lý thuyết)*.
   - [Digital-Systems-and-Computer-Architecture-Review.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Digital-Systems-and-Computer-Architecture-Review.pdf) *(586 trang — bản `.pptx` đi kèm: [Digital-Systems-and-Computer-Architecture-Review.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/00_Giao-trinh-Tong-hop/Digital-Systems-and-Computer-Architecture-Review.pptx))*.
2. **Chương 1 — Tổng quan & Phương pháp Thiết kế (`01_Tong-quan-va-Phuong-phap-Thiet-ke/`)**
   - [Ch1_Gioi-thieu-chung-ve-he-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/01_Tong-quan-va-Phuong-phap-Thiet-ke/Ch1_Gioi-thieu-chung-ve-he-nhung.pptx) *(284 slides)*.
   - [Digital-System-Design-Methods.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/01_Tong-quan-va-Phuong-phap-Thiet-ke/Digital-System-Design-Methods.pptx) *(Các phương pháp thiết kế hệ thống số)*.
3. **Chương 2 — Lập trình C Nhúng (`02_Lap-trinh-C-Nhung/`)**
   - [Ch2_Lap-trinh-C-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/02_Lap-trinh-C-Nhung/Ch2_Lap-trinh-C-nhung.pptx) *(196 slides — bản giảng HUST)* & [Embedded-C-Language-Programming_Full.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/02_Lap-trinh-C-Nhung/Embedded-C-Language-Programming_Full.pptx) *(258 slides đầy đủ)*.
   - [C-Programming-for-Embedded-System-Applications.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/02_Lap-trinh-C-Nhung/C-Programming-for-Embedded-System-Applications.pdf) & [Integrated-Development-Environment-IDE.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/02_Lap-trinh-C-Nhung/Integrated-Development-Environment-IDE.pdf).
4. **Chương 3 — Kiến trúc Phần mềm, FSM & Độ tin cậy (`03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/`)**
   - [Ch3_Cau-truc-phan-mem-nhung.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/Ch3_Cau-truc-phan-mem-nhung.pptx) *(139 slides — bản mới nhất)*.
   - [10_Programming-Paradigms_TT-vs-ET.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/10_Programming-Paradigms_TT-vs-ET.pdf) *(48 trang — WCET/BCET, Cyclic Executive, Time-Triggered vs Event-Triggered)*.
   - [SW-Design-and-IO-Synchronization.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/SW-Design-and-IO-Synchronization.pptx) *(227 slides)* & [FSM-and-Clocked-Sequential-Circuits.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/FSM-and-Clocked-Sequential-Circuits.ppt).
   - [Timeout-and-Watchdog.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/Timeout-and-Watchdog.ppt), [WD-and-Multi-Processor-Systems_I.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/WD-and-Multi-Processor-Systems_I.pptx) & [WD-and-Multi-Processor-Systems_II.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/03_Kien-truc-Phan-mem-FSM-va-Do-tin-cay/WD-and-Multi-Processor-Systems_II.ppt).
5. **Giao tiếp Ngoại vi & Mạng Công nghiệp (`04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/`)**
   - Phần cứng & Thực hành vi điều khiển: [Basic-Hardware-Circuits-for-MCU.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Basic-Hardware-Circuits-for-MCU.pdf), [Microcontrollers-in-Practice.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Microcontrollers-in-Practice.pdf).
   - Cơ cấu chấp hành, Hiển thị, Cảm biến, Lọc số & Điện tử công suất: [Actuators-Switches-and-Displays_Full.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Actuators-Switches-and-Displays_Full.ppt) *(kèm bản mở nhanh [Actuators-Switches-and-Displays_Reduced.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Actuators-Switches-and-Displays_Reduced.pptx))*, [Data-Converters-Sensors-and-Controllers_Full.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Data-Converters-Sensors-and-Controllers_Full.ppt), [Filters-and-Digital-Signal-Processing.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Filters-and-Digital-Signal-Processing.ppt), [Power-Electronics-for-Embedded.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Power-Electronics-for-Embedded.ppt).
   - Giao thức truyền thông: [Industrial-Networks_PLC-SCADA-DCS-Modbus-CAN.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/Industrial-Networks_PLC-SCADA-DCS-Modbus-CAN.pptx) và bộ bài giảng [SPI-va-SMBus-I2C](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/04_Giao-tiep-Ngoai-vi-va-Mang-Cong-nghiep/SPI-va-SMBus-I2C) (`SPI_Lecture_Part1..2.pdf`, `SMBus-I2C_Lecture_Part1..4.pdf`).
6. **Chương 4 — Vi điều khiển AVR (`05_Vi-dieu-khien-AVR/`)**
   - Chuỗi bài giảng `I -> IV`: [Ch4_AVR-Fundamentals_I.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/05_Vi-dieu-khien-AVR/Ch4_AVR-Fundamentals_I.ppt), [Ch4_AVR-Fundamentals_II.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/05_Vi-dieu-khien-AVR/Ch4_AVR-Fundamentals_II.ppt), [Ch4_AVR-Fundamentals_III.ppt](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/05_Vi-dieu-khien-AVR/Ch4_AVR-Fundamentals_III.ppt), [Ch4_AVR-Fundamentals_IV.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/05_Vi-dieu-khien-AVR/Ch4_AVR-Fundamentals_IV.pptx) *(+ bản `.ppt`)* và [ATmega32-Datasheet.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/05_Vi-dieu-khien-AVR/ATmega32-Datasheet.pdf).
7. **Chương 5 — Vi điều khiển ARM & STM32 (`06_Vi-dieu-khien-ARM-va-STM32/`)**
   - Slide HUST: [Ch5_ARM_I.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Ch5_ARM_I.pptx), [Ch5_ARM_II.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Ch5_ARM_II.pptx), [STM32_Chap1_Overview.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/STM32_Chap1_Overview.pptx).
   - Kiến trúc Cortex-M & NXP LPC2378: [Cortex-M-Architecture.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Cortex-M-Architecture.pdf), [Advantages-of-Cortex-M3.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Advantages-of-Cortex-M3.pdf), [Middleware-for-Cortex-M_CMSIS.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/Middleware-for-Cortex-M_CMSIS.pdf), [NXP-LPC2378-ARM7_I.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/NXP-LPC2378-ARM7_I.pptx), [NXP-LPC2378-ARM7_II.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/06_Vi-dieu-khien-ARM-va-STM32/NXP-LPC2378-ARM7_II.pptx).
8. **Chương 6 & 7 — Hệ điều hành Nhúng, Lập lịch RTOS & FreeRTOS (`07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/`)**
   - Tổng quan & Lý thuyết nhân OS/Lập lịch/Tài nguyên dùng chung: [Ch6_Embedded-OS-and-RTOS.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch6_Embedded-OS-and-RTOS.pptx), [11_Operating-System-Kernel.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/11_Operating-System-Kernel.pdf), [12_Operating-System-Scheduling.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/12_Operating-System-Scheduling.pdf), [13_Operating-System-Shared-Resources.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/13_Operating-System-Shared-Resources.pdf).
   - FreeRTOS chi tiết: [Ch7_FreeRTOS.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/Ch7_FreeRTOS.pdf) *(207 trang — tài liệu chính)*, [FreeRTOS-Enhanced-VIP_Extended.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/FreeRTOS-Enhanced-VIP_Extended.pdf) *(220 trang — bản mở rộng)*, [RTOS-Implementation-of-Nonlinear-System.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/07_He-dieu-hanh-Nhung-RTOS-va-FreeRTOS/RTOS-Implementation-of-Nonlinear-System.pdf).
9. **Chuyên đề IoT Platforms (`08_IoT-Platforms/`)**
   - [ARM-IoT-Solution-Overview.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/08_IoT-Platforms/ARM-IoT-Solution-Overview.pdf), [Review-of-SW-and-HW-IoT-Platforms.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/08_IoT-Platforms/Review-of-SW-and-HW-IoT-Platforms.pdf), [TI-IoT-Technology-Overview.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/01_Bai-giang-Chinh/08_IoT-Platforms/TI-IoT-Technology-Overview.pdf).

### C. `02_Thuc-hanh-va-Code-mau/` — Tutorial & Bộ Code mẫu theo Vi điều khiển
- [01_RTOS-FreeRTOS_LPC](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/01_RTOS-FreeRTOS_LPC) *(20 bài hướng dẫn FreeRTOS: Task, Queue, Semaphore, Mutex, Scheduler)*.
- [02_ARM-Cortex-M3_LPC1768](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/02_ARM-Cortex-M3_LPC1768) *(18 PDF + [Explore-Cortex-M3-LPC1768-DVB-14001-master.zip](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/02_ARM-Cortex-M3_LPC1768/Explore-Cortex-M3-LPC1768-DVB-14001-master.zip))*.
- [03_ARM7_LPC2148](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/03_ARM7_LPC2148) *(10 PDF + [LPC2148_Stick-master.zip](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/03_ARM7_LPC2148/LPC2148_Stick-master.zip))*.
- [04_AVR_ATmega32](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/04_AVR_ATmega32) *(23 PDF + [ATmega32_ExploreUltraAvrDevKit-master.zip](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/04_AVR_ATmega32/ATmega32_ExploreUltraAvrDevKit-master.zip))*.
- [05_Arduino](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/05_Arduino) *(4 giáo trình `es_arduino_*.pdf` + 19 bài thực hành + `MQ-sensor-codes-for-Arduino-master.zip`)*.
- [06_8051](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/06_8051) *(22 PDF + `8051_DevelopmentBoard-master.zip`)*.
- [07_PIC16F877A](file:///c:/D/20_HocTap/HUST/embedded-system/docs/02_Thuc-hanh-va-Code-mau/07_PIC16F877A) *(18 PDF + `Pic16f877a_ExploreUltraPicDevKit-master.zip` + `Labs/` + `Application-Examples/`)*.

### D. `03_Tai-lieu-Tham-khao-Mo-rong/` — Đọc thêm Chuyên sâu
- [01_ARM-Cortex-M3-Deep-Dive](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/01_ARM-Cortex-M3-Deep-Dive) — Bộ bài giảng chi tiết Cortex-M3 (`ARM-Fundamentals_Long_I/II`, `LPC1768-*_UAH.pdf`, `lec03/09/10/14`, chuỗi `Lecture 12..23` về ngoại vi Cortex-M3 & Stellaris, `Viettel-Tech-Demo-Presentation.pptx`).
- [02_RTOS-Mo-rong_AVR-va-8051](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/02_RTOS-Mo-rong_AVR-va-8051) — [FreeRTOS-with-AVR.pdf](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/02_RTOS-Mo-rong_AVR-va-8051/FreeRTOS-with-AVR.pdf) & [RTOS-RTX51-for-8051_Full.pptx](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/02_RTOS-Mo-rong_AVR-va-8051/RTOS-RTX51-for-8051_Full.pptx).
- [03_AVR-Mo-rong](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/03_AVR-Mo-rong), [04_8051-Nang-cao](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/04_8051-Nang-cao), [05_PIC-Mo-rong](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/05_PIC-Mo-rong), [06_Ung-dung-Robot-va-Dieu-khien](file:///c:/D/20_HocTap/HUST/embedded-system/docs/03_Tai-lieu-Tham-khao-Mo-rong/06_Ung-dung-Robot-va-Dieu-khien).
