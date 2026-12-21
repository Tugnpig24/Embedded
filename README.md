# Embedded – Node cảm biến môi trường STM32F103 + ESP32 Gateway

| Thư mục | Nội dung |
|---|---|
| `stm32_node/` | Firmware STM32F103 (RTOS tự viết, driver mức thanh ghi). Build: `cd stm32_node && make` |
| `esp32_gateway/` | Firmware ESP32: nhận UART từ STM → Wi-Fi → HTTPS → ThingsBoard. Xem `esp32_gateway/README.md` |
| `docs/` | Tài liệu môn học + bản đồ tri thức `docs/_knowledge-map/` |

Luồng dữ liệu toàn hệ thống: `esp32_gateway/DATAFLOW.md`. Ngữ cảnh cho AI agent: `AGENTS.md`.
