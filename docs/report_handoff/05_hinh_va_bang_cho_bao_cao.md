# 05. Hình và bảng nên có trong báo cáo/slide

## Hình cần có
1. **Sơ đồ khối hệ thống** (node 1, node 2, ESP32, ThingsBoard): có sẵn trong slide, sửa theo `03_`.
2. **Sơ đồ đấu nối ESP32 ↔ 2 STM** (TX/RX chéo, GND chung): node A: STM PB10/PB11 ↔ ESP GPIO16/17; node B: ↔ GPIO26/25; 3,3 V logic.
3. **Sơ đồ nguyên lý nguồn + cảm biến**: lấy từ `docs/KICAD_SCHEMATIC_SPEC.md` (bạn Đức làm KiCad).
4. **Biểu đồ luồng dữ liệu theo chặng**: dùng bảng 9 chặng ở `esp32_gateway/DATAFLOW.md` (có sẵn lý thuyết và số trang).
5. **Sơ đồ thời gian (timing diagram)** của chuỗi chu kỳ, vẽ từ mẫu dưới.
6. **Sơ đồ trạng thái FSM nhận khung** (9 trạng thái: SOF1, SOF2, NODE_ID, TYPE, SEQ, LEN, PAYLOAD, CRC_L, CRC_H).
7. **Ảnh thực tế**: màn hình node (đồng hồ, 6 thẻ), mạch demo, dashboard ThingsBoard, log ESP (đoạn có `crc_err=0`, `http_last=200`, `push 4 mau`).

## Bảng cần có
- Bảng chọn linh kiện (slide có, sửa theo `03_`).
- Bảng chân STM32 (mục 2 của `01_`).
- Bảng 11 task RTOS (mục 3 của `01_`).
- Khung truyền + payload 30 B (`esp32_gateway/DATAFLOW.md`).
- Bảng chu kỳ lấy mẫu có đối chiếu datasheet (`docs/timing/PROPOSAL.md` mục 2).
- Bảng kết quả thực nghiệm (mục 1 của `02_`).
- Bảng giới hạn và hướng phát triển (mục 3 của `02_`).

## Mẫu sơ đồ thời gian (vẽ lại bằng công cụ vẽ; mỗi ô = 1 s)

```
t (s)        0    1    2    3    4    5    6    7    8    ... 16
SHT31        |■   |■   |■   |■   |■   |■   |■   |■   |■        (1 s)
SGP40        |■   |■   |■   |■   |■   |■   |■   |■   |■        (1 s, bắt buộc)
BH1750       |■   |■   |■   |■   |■   |■   |■   |■   |■        (1 s)
BME680       |■        |    |■        |    |■        |         (3 s)
S8 (CO2)     |■        |■        |■        |■        |■        (2 s)
ZH03B        khung tự đến mỗi 1 s; task rút byte mỗi 200 ms
STM → ESP    DATA ----------▶ (4 s)  DATA ----------▶ DATA ...
PING/PONG    ▲(3 s)          ▲(6 s)           ▲(9 s)
ESP → cloud  ................ 4 gói trung bình ................▶ POST (16 s)
cảnh báo đổi        └──────▶ POST ngay (event-triggered)
```
Công thức giải thích: chu kỳ gói STM (4 s) > chu kỳ chậm nhất (3 s); chu kỳ cloud (16 s) = 4 × 4 s.
