// config.h - Tham so khong bi mat (chan, toc do, thoi gian). Thong tin bi mat nam trong secrets.h.
#pragma once
#include <stdint.h>

// ---- UART toi 2 node STM32 (noi cheo TX/RX; GND chung). KHONG dung GPIO1/3 (UART0 = USB/nap code) ----
// Node A -> UART2: STM PB10(TX3) -> GPIO16(RX2), STM PB11(RX3) <- GPIO17(TX2)
constexpr int NODE_A_RX = 16, NODE_A_TX = 17;
// Node B -> UART1 (gan lai chan, vi chan mac dinh GPIO9/10 noi flash): GPIO26 = RX1, GPIO25 = TX1
constexpr int NODE_B_RX = 26, NODE_B_TX = 25;
constexpr uint32_t UART_BAUD = 115200;      // phai khop usart3_init_115200() ben STM32
constexpr size_t UART_RX_BUFFER = 512;      // bo dem RX phan cung/driver

// ---- Thoi gian (ms) - khop voi Task_Gateway ben STM32: DATA 2000, PING 3000, offline > 9000 ----
constexpr uint32_t NODE_OFFLINE_MS = 9000;  // khong nhan khung nao tu node -> coi la mat ket noi
constexpr uint32_t RX_POLL_MS = 5;          // chu ky doc UART (5 ms ~ 57 byte @115200 < bo dem 512)
constexpr uint32_t SUPERVISOR_MS = 500;
constexpr uint32_t STATUS_PRINT_MS = 5000;
#define LOG_FRAMES 1   // 1 = in moi khung DATA/PING nhan duoc (de debug / chup log bao cao), 0 = tat

// ---- Queue giua cac task nhan UART va task day len cloud ----
constexpr int UPLINK_QUEUE_LEN = 8;

// ---- Uu tien task FreeRTOS (so lon = uu tien cao, giong nhan RTOS tren STM32) ----
constexpr int PRIO_NODE_RX = 3, PRIO_UPLINK = 2, PRIO_SUPERVISOR = 2, PRIO_STATUS = 1;

// ---- ThingsBoard HTTP Device API (khop slide 7: Wi-Fi/HTTP). Qua cong 443 (HTTPS) vi may chu nam sau proxy,
//      cong MQTT 1883/8883 khong thong. Moi node STM32 = 1 thiet bi ThingsBoard co access token rieng. ----
constexpr uint16_t TB_HTTP_PORT = 443;
constexpr uint32_t HTTP_TIMEOUT_MS = 5000;
constexpr size_t HTTP_JSON_BUF = 512;
// Chu ky day len cloud (ms): ESP32 lay TRUNG BINH cac khung trong cua so roi day 1 lan; doi trang thai canh bao thi day ngay.
// Demo 16 s (= 4 chu ky STM); trien khai that nen 60 000 ms (RESET Air Grade A: >= 1 lan/phut; WELL v2 <= 10 phut) - xem docs/timing/PROPOSAL.md.
constexpr uint32_t CLOUD_PUSH_MS = 16000;       // JSON phang toi da ~ 300 B (6 cam bien)
