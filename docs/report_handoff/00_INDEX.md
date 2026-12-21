# Gói bàn giao cho giai đoạn viết báo cáo và làm slide

Cập nhật: 2026-12-22. Đề tài: hệ thống giám sát chất lượng không khí đa điểm, STM32F103 + RTOS tự viết, ESP32 gateway, ThingsBoard.
Nhóm: Nguyễn Lương Đức (20232568), Nguyễn Thanh Tùng (20232601). GVHD: TS. Nguyễn Cảnh Quang. Môn: Thiết kế hệ thống nhúng (EE4251/EE4401).

## Đọc theo thứ tự này (tổng cộng khoảng 6 nghìn từ, đủ để viết cả báo cáo)

| # | File | Dùng để |
|---|---|---|
| 1 | `01_he_thong_tong_quan.md` | Sự thật về hệ thống: phần cứng, chân, giao thức, task RTOS, chuỗi chu kỳ, cloud, giao diện. **Nguồn số liệu duy nhất cho slide và báo cáo.** |
| 2 | `02_bang_chung_va_gioi_han.md` | Kết quả đã đo/quan sát được, lỗi phần cứng đã gặp và cách xử lý, giới hạn cần nói thật |
| 3 | `03_slide_can_sua.md` | Danh sách chỗ trong slide Google đang sai hoặc lỗi thời so với code |
| 4 | `04_hoi_dap_bao_ve.md` | Câu hỏi hội đồng dễ hỏi và đáp án có căn cứ |
| 5 | `05_hinh_va_bang_cho_bao_cao.md` | Danh sách hình/bảng nên có, kèm sơ đồ chu kỳ dạng văn bản để vẽ lại |
| 6 | `06_phan_tich_rtos.md` | Phân tích RTOS hiện tại: cơ chế kernel, luồng task, thời gian (đo được và ước lượng), điểm mạnh/yếu, việc nên đo thêm |

## Tài liệu gốc trong repo (chỉ mở khi cần số trang hoặc chi tiết)

- `esp32_gateway/DATAFLOW.md`: luồng dữ liệu từng chặng, kèm lý thuyết môn học và số trang (bản đồ tri thức).
- `docs/timing/PROPOSAL.md` + `sensor_timing_sources.csv` + `guidance_sources.csv`: nguồn tra cứu chu kỳ đo/báo cáo (có URL).
- `docs/KICAD_SCHEMATIC_SPEC.md`: đặc tả sơ đồ nguyên lý (nguồn pin, boost, LDO, đấu dây từng cảm biến).
- `report.md` (gốc repo): tóm tắt phần KiCad và dashboard ThingsBoard `env-embedded` do bạn Đức/agent khác làm.
- `docs/00_De-cuong-va-On-thi/Huong-dan-Tra-cuu-cho-Project-STM32.md`: ánh xạ project với lý thuyết môn + câu hỏi bảo vệ.
- `docs/_knowledge-map/map_*.md`: bản đồ tri thức môn học (tìm theo từ khóa, không đọc hết; tổng 300 KB).
- `AGENTS.md`: ngữ cảnh kỹ thuật cho agent (bảng task, chân, quy ước).

## Quy tắc khi dùng (tiết kiệm token, tránh sai)

1. **Không đọc** `docs/01_*`, `02_*`, `03_*` (PDF/PPT môn học, ~800 MB). Cần lý thuyết thì tra `docs/_knowledge-map/` rồi mới mở đúng trang.
2. **Không đọc** `esp32_gateway/secrets.h` (Wi-Fi và token thật), `stm32_node/build/`, `.DS_Store`.
3. Số trang trong bản đồ tri thức chưa đối chiếu tay hết: mở đúng slide kiểm lại trước khi trích trong báo cáo.
4. Số liệu trong `01_` và `02_` đã đối chiếu với code ngày 2026-12-22. Nếu code đổi, sửa `01_` trước rồi mới sửa slide.
5. Khi nói về giới hạn, dùng đúng mục "Giới hạn" ở `02_`, không tự thêm tuyên bố chưa kiểm chứng (ví dụ "đạt chuẩn RESET Air").
6. Slide Google: đọc từng slide bằng `read_slide_page`, không đọc cả bản trình bày một lần (rất tốn token).
