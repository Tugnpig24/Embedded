# YÊU CẦU VẼ SƠ ĐỒ NGUYÊN LÝ KICAD (MODULE-LEVEL BLOCK SCHEMATIC)

Tài liệu đặc tả kết nối phần cứng mạch chính **STM32F103 Environmental Sensor Node** (và khối kết nối về **ESP32 Gateway**), dùng để gửi sang `maylab3` cho Antigravity chạy **KiCad MCP**.

> **Phong cách vẽ yêu cầu:** **Module / Breakout Board trên PCB chính**
> - **KHÔNG** vẽ mạch rời chi tiết bên trong từng module (bỏ qua tụ lọc nhỏ, cuộn cảm của mạch boost, mạch nạp/thạch anh trên kit Blue Pill).
> - Mỗi Kit / Module biểu diễn bằng **1 symbol dạng khối chữ nhật / Connector / IC tùy chỉnh** chỉ gồm **các chân thực sự sử dụng**.
> - Dùng **Power Symbols** (`+5V`, `+3V3`, `GND`) và **Net Labels** trùng tên để sơ đồ thoáng, nhìn vào hiểu ngay chân nào nối đi đâu.

---

## 1. DANH SÁCH NET NGUỒN (POWER RAILS)

| Tên Net | Mô tả |
|---|---|
| `GND` | Mass chung toàn mạch (Pin/TP4056 `OUT-`, Boost, AMS1117, STM32, mọi cảm biến, TFT, LED cảnh báo, đường sang ESP32) |
| `VBAT_P` / `VBAT_N` | Cực dương / âm từ Pin Li-Ion/Li-Po 1S (3.7V–4.2V) vào `B+` / `B-` của mạch sạc bảo vệ TP4056 |
| `VPWR_PROT` | Ngõ ra sau bảo vệ `OUT+` của TP4056 (có thể qua 1 công tắc nguồn `SW_PWR`) cấp vào `VIN+` của mạch Boost |
| `+5V` | Ngõ ra `VOUT+` của mạch Boost XT3608 (MT3608). Cấp cho: đầu vào `AMS1117-3.3`, chân `5V` của Kit STM32F103, `SenseAir S8`, `Winsen ZH03B` |
| `+3V3` | Ngõ ra `VOUT` của `AMS1117-3.3`. Cấp cho: 4 cảm biến I2C (`SHT31`, `SGP40`, `BME680`, `BH1750`) và `ILI9341_TFT_2.4` |

---

## 2. KHỐI NGUỒN (POWER BLOCK)

1. **`BT1` — Pin Li-Ion 1S (3.7V–4.2V)**
   - `POS (+)` → `VBAT_P`
   - `NEG (-)` → `VBAT_N`

2. **`MOD_CHG1` — Module sạc & bảo vệ Pin `TP4056_Protected`** *(có IC bảo vệ DW01 + MOSFET, tách riêng `B+/B-` và `OUT+/OUT-`)*
   - `IN+` / `IN-` : Cổng sạc 5V (USB trên module, ghi chú `5V_USB_CHG`)
   - `B+` → `VBAT_P`
   - `B-` → `VBAT_N`
   - `OUT+` → *(qua công tắc nguồn `SW_PWR` nếu vẽ)* → `VPWR_PROT`
   - `OUT-` → `GND`

3. **`MOD_BST1` — Module Boost DC-DC `XT3608 (MT3608)` (Boost lên 5V)**
   - `VIN+` → `VPWR_PROT`
   - `VIN-` → `GND`
   - `VOUT+` → `+5V`
   - `VOUT-` → `GND`

4. **`U_LDO1` — `AMS1117-3.3` (Hạ áp 5V xuống 3.3V cho cảm biến 3.3V)** *(có thể đặt tượng trưng 2 tụ `C_IN`, `C_OUT` 10µF hoặc vẽ dạng khối module AMS1117-3V3 3 chân)*
   - `VIN` → `+5V`
   - `GND` → `GND`
   - `VOUT` → `+3V3`

---

## 3. KHỐI VI ĐIỀU KHIỂN TRUNG TÂM (`U_MCU1` — Kit `STM32F103C8T6_BluePill`)

> Chỉ vẽ symbol Kit gồm đúng các chân có kết nối dưới đây.
> - LED trạng thái `PC13` (active LOW) và cổng nạp SWD (`PA13/PA14`) đã nằm sẵn trên Kit Blue Pill.
> - **Cảnh báo:** SPI1 màn hình TFT **ĐÃ REMAP** sang `PB3/PB4/PB5` (`SPI1_REMAP=1`, `SWJ_CFG=010`). **KHÔNG** nối màn hình vào `PA4/PA5/PA7` (comment cũ ở `stm32_node/main.c:186` đã lỗi thời).

| Chân trên Kit STM32 | Tên Net (Net Label) | Chức năng / Nối tới đâu | Nguồn code đối chiếu |
|---|---|---|---|
| `5V` | `+5V` | Nguồn 5V nuôi Kit (qua LDO trên Kit xuống 3.3V cho MCU) | — |
| `GND` | `GND` | Mass chung | — |
| `PA0` | `BTN_WAKE` | Nút nhấn đánh thức màn hình (Input Pull-Up nội, `EXTI0` falling → nhấn nối `GND`) | `pwr_iwdg_reg.c:84-93` |
| `PA2` | `UART2_TX_ZH03B` | USART2 TX (9600 bps) → nối vào chân `RXD` của cảm biến bụi `ZH03B` | `usart_reg.c:57-68` |
| `PA3` | `UART2_RX_ZH03B` | USART2 RX (9600 bps) ← nối từ chân `TXD` của cảm biến bụi `ZH03B` | `usart_reg.c:57-68` |
| `PA9` | `UART1_TX_S8` | USART1 TX (9600 bps) → nối vào chân `UART_RxD` của `SenseAir S8` | `usart_reg.c:30-40` |
| `PA10` | `UART1_RX_S8` | USART1 RX (9600 bps) ← nối từ chân `UART_TxD` của `SenseAir S8` | `usart_reg.c:30-40` |
| `PB1` | `GW_RS485_DERE` | Điều khiển hướng `DE/RE` (dự phòng RS485, HIGH=TX / LOW=RX) | `usart_reg.c:85-113` |
| `PB3` | `TFT_SCK` | SPI1_SCK (Remap) → chân `SCK` màn hình TFT ILI9341 | `spi_dma_reg.c:14-20` |
| `PB4` | `TFT_CS` | GPIO Output → chân `CS` màn hình TFT ILI9341 | `spi_dma_reg.c:14-20` |
| `PB5` | `TFT_MOSI` | SPI1_MOSI (Remap) → chân `SDI (MOSI)` màn hình TFT ILI9341 | `spi_dma_reg.c:14-20` |
| `PB6` | `I2C1_SCL` | I2C1 Clock (~80 kHz bit-bang Open-Drain) → chung 4 cảm biến I2C | `i2c_reg.c:36-47` |
| `PB7` | `I2C1_SDA` | I2C1 Data (~80 kHz bit-bang Open-Drain) → chung 4 cảm biến I2C | `i2c_reg.c:36-47` |
| `PB8` | `TFT_BL_PWM` | PWM đèn nền 2 kHz (TIM4 ISR) → chân `LED` màn hình TFT ILI9341 | `pwr_iwdg_reg.c:72-77` |
| `PB9` | `LED_ALARM_OUT` | LED cảnh báo ngoài (active HIGH, ~1 Hz khi có alarm) → `R_ALARM` (330 Ω) → `D_ALARM` → `GND` | `pwr_iwdg_reg.c:67-70,101-103` |
| `PB10` | `GW_UART3_TX` | USART3 TX (115200 bps) → gửi dữ liệu sang `RX` của ESP32 Gateway | `usart_reg.c:85-103` |
| `PB11` | `GW_UART3_RX` | USART3 RX (115200 bps) ← nhận ACK/PONG từ `TX` của ESP32 Gateway | `usart_reg.c:85-103` |
| `PB12` | `TFT_DC` | GPIO Output → chân `DC (RS)` màn hình TFT ILI9341 | `spi_dma_reg.c:22-25` |
| `PB13` | `TFT_RST` | GPIO Output → chân `RESET` màn hình TFT ILI9341 | `spi_dma_reg.c:22-25` |
| `PB15` | `JMP_NODE_ID` | Jumper chọn ID (Input Pull-Up nội: nối `GND` = Node 1 `0x01`, để hở = Node 2 `0x02`) | `pwr_iwdg_reg.c:79-99` |

---

## 4. CÁC MODULE CẢM BIẾN, MÀN HÌNH & PHẦN TỬ I/O TRÊN NODE

### A. Nhóm 4 Module Cảm biến Bus I2C1 (Nguồn `+3V3`, mắc song song `I2C1_SCL` & `I2C1_SDA`)
*(Các module breakout đã có sẵn trở pull-up I2C trên module; nếu muốn rõ sơ đồ có thể vẽ thêm 2 trở `R_PU_SCL`, `R_PU_SDA` 4.7 kΩ kéo lên `+3V3` hoặc ghi chú "Pull-ups on breakout modules".)*

1. **`MOD_SHT31` — Cảm biến Nhiệt độ & Độ ẩm `SHT31` (Addr `0x44` / `0x45`)**
   - `VCC` → `+3V3`
   - `GND` → `GND`
   - `SCL` → `I2C1_SCL`
   - `SDA` → `I2C1_SDA`

2. **`MOD_SGP40` — Cảm biến Khí VOC `SGP40` (Addr `0x59`)**
   - `VCC` → `+3V3`
   - `GND` → `GND`
   - `SCL` → `I2C1_SCL`
   - `SDA` → `I2C1_SDA`

3. **`MOD_BME680` — Cảm biến Khí áp / Gas / Môi trường `BME680` (Addr `0x76` / `0x77`)**
   - `VCC` → `+3V3`
   - `GND` → `GND`
   - `SCL` → `I2C1_SCL`
   - `SDA` → `I2C1_SDA`

4. **`MOD_BH1750` — Cảm biến Ánh sáng `BH1750 (GY-302)` (Addr `0x23` / `0x5C`)**
   - `VCC` → `+3V3`
   - `GND` → `GND`
   - `SCL` → `I2C1_SCL`
   - `SDA` → `I2C1_SDA`
   - *(Chân `ADDR` nối `GND` hoặc bỏ trống để giữ địa chỉ `0x23`)*

### B. Nhóm 2 Module Cảm biến UART (Nguồn nuôi `+5V`, mức logic UART `3.3V`, NỐI CHÉO TX/RX)

5. **`MOD_S8` — Cảm biến CO₂ NDIR `SenseAir S8` (Modbus UART 9600 bps)**
   - `G+ (5V)` → `+5V`
   - `G0 (GND)` → `GND`
   - `UART_RxD` ← `UART1_TX_S8` *(từ STM32 `PA9`)*
   - `UART_TxD` → `UART1_RX_S8` *(vào STM32 `PA10`)*

6. **`MOD_ZH03B` — Cảm biến Bụi mịn Laser `Winsen ZH03B` (UART 9600 bps)**
   - `Pin 1 (VCC 5V)` → `+5V`
   - `Pin 2 (GND)` → `GND`
   - `Pin 4 (RXD)` ← `UART2_TX_ZH03B` *(từ STM32 `PA2`)*
   - `Pin 5 (TXD)` → `UART2_RX_ZH03B` *(vào STM32 `PA3`)*

### C. Màn hình Hiển thị SPI TFT

7. **`MOD_LCD1` — Màn hình `2.4" TFT SPI 240x320 ILI9341 (v1.3)`**
   - `VCC` → `+3V3` *(ghi chú: hoặc `+5V` nếu dùng LDO sẵn trên màn hình — jumper `J1` mở)*
   - `GND` → `GND`
   - `CS` ← `TFT_CS` *(STM32 `PB4`)*
   - `RESET` ← `TFT_RST` *(STM32 `PB13`)*
   - `DC (RS)` ← `TFT_DC` *(STM32 `PB12`)*
   - `SDI (MOSI)` ← `TFT_MOSI` *(STM32 `PB5`)*
   - `SCK` ← `TFT_SCK` *(STM32 `PB3`)*
   - `LED` ← `TFT_BL_PWM` *(STM32 `PB8`)*
   - `SDO (MISO)` → Không kết nối (`NC`)

### D. Nút nhấn, Jumper cấu hình & LED Cảnh báo rời trên mạch Node

8. **`SW_WAKE` — Nút nhấn thường hở (Push Button)**
   - Chân 1 → `BTN_WAKE` *(STM32 `PA0`, dùng Pull-Up nội)*
   - Chân 2 → `GND`

9. **`JP_ID` — Jumper 2 chân chọn `NODE_ID` (Header 1x2)**
   - Chân 1 → `JMP_NODE_ID` *(STM32 `PB15`, dùng Pull-Up nội)*
   - Chân 2 → `GND` *(Ghi chú cạnh symbol: `Closed = Node 1 (0x01)`, `Open = Node 2 (0x02)`)*

10. **`R_ALARM` + `D_ALARM` — LED cảnh báo ngoài (Active HIGH)**
    - `LED_ALARM_OUT` *(STM32 `PB9`)* → `R_ALARM` (**330 Ω**) → Anode của `D_ALARM` (LED đỏ)
    - Cathode của `D_ALARM` → `GND`

---

## 5. KẾT NỐI GIAO TIẾP VỀ GATEWAY (`J_GW` & KHỐI `U_ESP32`)

Trên mỗi mạch Node STM32 đặt 1 header 4 chân **`J_GW` (Gateway Port @ 115200 bps)**:
- `Pin 1` : `GW_UART3_TX` *(STM32 `PB10`)*
- `Pin 2` : `GW_UART3_RX` *(STM32 `PB11`)*
- `Pin 3` : `GW_RS485_DERE` *(STM32 `PB1` — dự phòng khi gắn qua module RS485)*
- `Pin 4` : `GND`

*(Vẽ thêm ở góc phải sơ đồ khối **`U_ESP32` — Kit `ESP32_DevKit_V1` (Gateway trung tâm nhận 2 Node STM32)** để thể hiện đủ kết nối toàn hệ thống, đối chiếu `esp32_gateway/config.h:5-10`)*:
- **Node 1 (`J_GW` của mạch STM32 #1, đóng `JP_ID`) ↔ ESP32 UART2:**
  - Node 1 `PB10 (GW_UART3_TX)` → ESP32 **`GPIO16 (RX2)`**
  - Node 1 `PB11 (GW_UART3_RX)` ← ESP32 **`GPIO17 (TX2)`**
  - Node 1 `GND` ↔ ESP32 **`GND`**
- **Node 2 (`J_GW` của mạch STM32 #2, mở `JP_ID`) ↔ ESP32 UART1:**
  - Node 2 `PB10 (GW_UART3_TX)` → ESP32 **`GPIO26 (RX1)`**
  - Node 2 `PB11 (GW_UART3_RX)` ← ESP32 **`GPIO25 (TX1)`**
  - Node 2 `GND` ↔ ESP32 **`GND`**
- **Nguồn ESP32:** `5V / USB` và `GND` *(KHÔNG dùng `GPIO1/GPIO3` vì là UART0 nạp/debug USB)*.

---

## 6. BỐ CỤC TRÌNH BÀY SƠ ĐỒ (LAYOUT GỢI Ý CHO KICAD)

| Vùng trên bản vẽ | Khối / Linh kiện đặt vào |
|---|---|
| **Góc trên-trái** | Khối Nguồn: `BT1` → `MOD_CHG1 (TP4056)` → `SW_PWR` (tùy chọn) → `MOD_BST1 (XT3608, +5V)` → `U_LDO1 (AMS1117-3.3, +3V3)` |
| **Chính giữa** | Kit `U_MCU1 (STM32F103C8T6_BluePill)` + `SW_WAKE` (`PA0`), `JP_ID` (`PB15`), `R_ALARM`+`D_ALARM` (`PB9`) |
| **Bên trái-dưới** | Cụm 4 module I2C1 (`MOD_SHT31`, `MOD_SGP40`, `MOD_BME680`, `MOD_BH1750`) xếp dọc chung đường bus `I2C1_SCL` / `I2C1_SDA` |
| **Bên phải-trên** | Màn hình `MOD_LCD1 (2.4" TFT ILI9341)` nối cụm SPI1 Remap (`PB3/PB4/PB5/PB8/PB12/PB13`) |
| **Bên phải-dưới** | 2 cảm biến UART 5V (`MOD_S8`, `MOD_ZH03B`) + Header `J_GW` nối sang khối `U_ESP32 (ESP32_DevKit_V1)` |
