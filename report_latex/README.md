# report_latex — Báo cáo đầy đủ của project

Biên dịch: `cd report_latex && make` (cần TeX Live/MacTeX có `latexmk`, gói `vietnam`/babel-vietnamese, `extsizes`, `tikz`).
Hoặc nén thư mục này và upload lên Overleaf (compiler: pdfLaTeX, main file: `main.tex`).

- `main.tex`: tệp chính, nạp các chương trong `chapters/`.
- `chapters/`: mỗi chương một tệp; `00_cover.tex` chứa tên nhóm/GVHD/đề tài (sửa ở đây). Bản rút gọn còn 29 trang (11pt, giãn dòng 1.2, không có mục lục hình/bảng); `A_bang_chan.tex`, `B_khung_payload.tex` không còn được nạp (đã gộp bảng chân vào Chương 3, bảng payload vào Chương 5) và `00_abbrev.tex` nằm cùng trang Tóm tắt.
- `figures/`: đặt ảnh thật (màn hình node, dashboard, log ESP, sơ đồ KiCad) với tên gợi ý trong chương 9.
- `references.bib`: tài liệu tham khảo.
- Mục `% TODO` trong chương là chỗ còn thiếu bằng chứng (ảnh, số đo). Số liệu lấy từ `docs/report_handoff/01_`, `02_`, `06_`; không viết thêm tuyên bố chưa kiểm chứng.
- Không đưa Wi-Fi/token ThingsBoard (`esp32_gateway/secrets.h`) vào báo cáo.

## Quy tắc vẽ hình
Mọi hình (diagram, timing, sơ đồ khối, FSM, khung truyền) phải học cách minh hoạ từ slide bài giảng đúng chương (tra `docs/_knowledge-map/map_*.md`, render PDF bằng `pdftoppm`), vẽ theo phong cách đó và ghi nguồn trong caption.

## Mô phỏng (sim/)
- `sim/gateway_sim.cpp`: chạy mã giao thức ESP32 thật trên máy tính, sinh `figures/esp_log.txt` (xem Chương 6).
- `sim/sched_trace.py`: mô phỏng bộ lập lịch của nhân RTOS theo `rtos_kernel.c`, sinh `figures/sched_trace.tex` (Hình giản đồ thực thi, Chương 4). Chạy: `python3 sim/sched_trace.py figures/sched_trace.tex`. Thời gian CPU suy ra từ tốc độ bit, chưa đo.
