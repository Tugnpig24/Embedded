// esp32_gateway.ino - ESP32 DevKit: Gateway STM32 (UART, khung CRC16) -> Wi-Fi -> HTTP(S) -> ThingsBoard.
// Framework: Arduino-ESP32 (chay tren FreeRTOS). Khong can thu vien ngoai (HTTPClient, WiFiClientSecure co san).
// Luong du lieu & anh xa ly thuyet: xem DATAFLOW.md.
//
// Mo hinh task (giong thiet ke RTOS ben STM32: moi viec mot task, noi nhau bang queue):
//   taskNodeRx[A,B] (prio 3) : doc UART -> FSM phan tich khung -> tra ACK/PONG ngay -> day Telemetry vao queue
//   taskUplink      (prio 2) : cho Wi-Fi -> lay queue -> JSON -> HTTP POST len ThingsBoard (moi node 1 token)
//   taskSupervisor  (prio 2) : timeout 9 s moi node -> danh dau offline
//   taskStatus      (prio 1) : in bao cao tinh trang ra Serial Monitor
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "config.h"
#include "gw_proto.h"
#include "secrets.h"   // xem secrets.example.h

// Moi node STM32 = 1 thiet bi ThingsBoard rieng (HTTP Device API chi nhan 1 token / 1 thiet bi).
// Neu secrets.h chua co token rieng thi dung TB_TOKEN chung (2 node se gop vao 1 thiet bi).
#ifndef TB_TOKEN_NODE1
#define TB_TOKEN_NODE1 TB_TOKEN
#define TB_SHARED_TOKEN 1
#endif
#ifndef TB_TOKEN_NODE2
#define TB_TOKEN_NODE2 TB_TOKEN
#define TB_SHARED_TOKEN 1
#endif

struct NodeCtx {
  const char *label;           // "A"/"B" (theo cong UART, de log)
  HardwareSerial *ser;
  int rx_pin, tx_pin;
  gw::Parser parser;           // chi task RX cua node nay dung -> khong can khoa
  volatile bool online;
  volatile uint8_t node_id;    // NODE_ID that do STM bao trong khung (PB15 jumper: 1 hoac 2)
  volatile uint32_t last_rx_ms;
  volatile uint32_t data_rx, ping_rx, q_drop;
};

struct UplinkMsg {
  uint8_t node_id;
  gw::Telemetry t;
};

static NodeCtx g_nodes[2];
static QueueHandle_t g_q_uplink;
static WiFiClientSecure g_tls;
static HTTPClient g_http;
static volatile uint32_t g_pub_ok, g_pub_fail;
static volatile int g_last_http = 0;   // ma tra ve HTTP gan nhat (200 = OK, 401 = sai token, <0 = loi mang/TLS)

// ---------------------------------------------------------------- UART RX (FSM + ACK/PONG)
static void sendReply(NodeCtx &n, uint8_t type, const gw::Frame &req) {
  uint8_t out[gw::FRAME_MAX];
  // Kem gio NTP (giay trong ngay, UTC+7) de STM hien dong ho; chua dong bo thi gui khung rong
  uint8_t pl[4];
  size_t plen = 0;
  time_t now = time(nullptr);
  if (now > 1700000000) {
    struct tm lt;
    localtime_r(&now, &lt);
    uint32_t sod = (uint32_t)lt.tm_hour * 3600U + (uint32_t)lt.tm_min * 60U + (uint32_t)lt.tm_sec;
    pl[0] = (uint8_t)sod; pl[1] = (uint8_t)(sod >> 8); pl[2] = (uint8_t)(sod >> 16); pl[3] = (uint8_t)(sod >> 24);
    plen = 4;
  }
  size_t len = gw::build_frame(out, req.node_id, type, req.seq, plen ? pl : nullptr, plen);  // echo NODE_ID + SEQ
  n.ser->write(out, len);
}

static void onFrame(NodeCtx &n, const gw::Frame &f) {
  n.last_rx_ms = millis();
  n.node_id = f.node_id;
  if (!n.online) {
    n.online = true;
    Serial.printf("[node %s] ONLINE (NODE_ID=%u)\n", n.label, f.node_id);
  }
  switch (f.type) {
    case gw::MSG_DATA: {
      gw::Telemetry t;
      if (!gw::decode_data(f, t)) break;
      n.data_rx++;
#if LOG_FRAMES
      {
        char js[640];
        size_t jl = gw::telemetry_to_json(t, f.node_id, js, sizeof js);
        Serial.printf("[%lu ms][node %s] DATA seq=%u -> %s\n", (unsigned long)millis(), n.label, f.seq, jl ? js : "(json overflow)");
      }
#endif
      sendReply(n, gw::MSG_ACK, f);              // ACK o tang lien ket: STM van "online" du Wi-Fi/cloud mat
      UplinkMsg m{f.node_id, t};
      if (xQueueSend(g_q_uplink, &m, 0) != pdTRUE) n.q_drop++;   // queue day -> bo goi cu, khong chan
      break;
    }
    case gw::MSG_PING:
      n.ping_rx++;
#if LOG_FRAMES
      Serial.printf("[%lu ms][node %s] PING seq=%u -> PONG\n", (unsigned long)millis(), n.label, f.seq);
#endif
      sendReply(n, gw::MSG_PONG, f);
      break;
    default:                                     // PONG/ACK tu STM: khong dung
      break;
  }
}

static void taskNodeRx(void *arg) {
  NodeCtx &n = *static_cast<NodeCtx *>(arg);
  gw::Frame f;
  for (;;) {
    while (n.ser->available()) {
      if (n.parser.feed((uint8_t)n.ser->read(), f)) onFrame(n, f);
    }
    vTaskDelay(pdMS_TO_TICKS(RX_POLL_MS));       // nhuong CPU: tranh kich watchdog cua ESP32
  }
}

// ---------------------------------------------------------------- Supervisor (timeout 9 s)
static void taskSupervisor(void *) {
  for (;;) {
    uint32_t now = millis();
    for (auto &n : g_nodes) {
      if (n.online && (now - n.last_rx_ms) > NODE_OFFLINE_MS) {
        n.online = false;
        Serial.printf("[node %s] OFFLINE (khong co khung > %u ms)\n", n.label, (unsigned)NODE_OFFLINE_MS);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(SUPERVISOR_MS));
  }
}

// ---------------------------------------------------------------- Uplink: Wi-Fi + HTTPS + ThingsBoard
// ThingsBoard HTTP Device API: POST https://<host>/api/v1/<access token>/telemetry, body = JSON phang.
// Thanh cong -> 200. Sai token -> 401. Server tu gan thoi gian nhan (khong gui "ts").
static const char *tokenFor(uint8_t node_id) { return node_id == 2 ? TB_TOKEN_NODE2 : TB_TOKEN_NODE1; }

static int postTelemetry(uint8_t node_id, const char *json) {
  char path[96];
  snprintf(path, sizeof path, "/api/v1/%s/telemetry", tokenFor(node_id));
  if (!g_http.begin(g_tls, TB_HOST, TB_HTTP_PORT, path, true)) return -1;
  g_http.addHeader("Content-Type", "application/json");
  int code = g_http.POST((uint8_t *)json, strlen(json));
  g_http.end();                                          // setReuse(true): socket TLS duoc giu lai cho lan sau
  return code;
}

static void taskUplink(void *) {
  g_tls.setInsecure();                                   // DEMO: khong kiem chung chung chi; xem README (muon an toan: setCACert)
  g_http.setReuse(true);                                 // keep-alive: tranh bat tay TLS moi lan gui
  g_http.setTimeout(HTTP_TIMEOUT_MS);

  // Moi node: bo gom trung binh cua so + moc thoi gian lan day truoc. Do day (STM 4 s), bao cao thua (CLOUD_PUSH_MS).
  gw::Aggregator agg[2];
  uint32_t last_push[2] = {0, 0};
  uint8_t last_alarm[2] = {0, 0};
  bool pushed_once[2] = {false, false};

  for (;;) {
    UplinkMsg m;
    if (xQueueReceive(g_q_uplink, &m, pdMS_TO_TICKS(200)) != pdTRUE) continue;   // cho co thoi han, khong busy-wait
    int i = (m.node_id == 2) ? 1 : 0;
    agg[i].add(m.t);

    uint32_t now = millis();
    bool alarm_changed = pushed_once[i] && (m.t.alarm_mask != last_alarm[i]);     // doi trang thai canh bao -> day ngay
    bool due = !pushed_once[i] || (now - last_push[i]) >= CLOUD_PUSH_MS;           // mau dau tien hoac het cua so
    if (!due && !alarm_changed) continue;

    gw::Telemetry avg;
    uint16_t n = agg[i].samples();
    bool ok_avg = agg[i].average(avg);
    agg[i].reset();
    last_push[i] = now;
    last_alarm[i] = m.t.alarm_mask;
    pushed_once[i] = true;
    if (!ok_avg) continue;
    if (WiFi.status() != WL_CONNECTED) { g_pub_fail++; continue; }                // mat Wi-Fi: bo goi (ACK da tra o tang UART)

    char js[HTTP_JSON_BUF];
    size_t len = gw::telemetry_to_json_flat(avg, js, sizeof js);
    int code = len ? postTelemetry(m.node_id, js) : -100;
    g_last_http = code;
    if (code == 200) {
      g_pub_ok++;
#if LOG_FRAMES
      Serial.printf("[cloud] node %u push %u mau%s\n", (unsigned)m.node_id, (unsigned)n, alarm_changed ? " (canh bao doi)" : "");
#endif
    } else {
      g_pub_fail++;
      Serial.printf("[http] node %u POST that bai, code=%d (%s)\n", (unsigned)m.node_id, code,
                    code == 401 ? "sai access token" : code < 0 ? HTTPClient::errorToString(code).c_str() : "xem ThingsBoard");
    }
  }
}

// ---------------------------------------------------------------- Status
static void taskStatus(void *) {
  for (;;) {
    Serial.printf("[status] wifi=%s http_last=%d pub_ok=%u pub_fail=%u\n",
                  WiFi.status() == WL_CONNECTED ? "OK" : "DOWN", (int)g_last_http,
                  (unsigned)g_pub_ok, (unsigned)g_pub_fail);
    { time_t t = time(nullptr); Serial.printf("  ntp=%s epoch=%ld\n", t > 1700000000 ? "OK" : "CHUA", (long)t); }
    for (auto &n : g_nodes)
      Serial.printf("  node %s: %s id=%u data=%u ping=%u frames_ok=%u crc_err=%u len_err=%u q_drop=%u\n", n.label,
                    n.online ? "ONLINE" : "offline", (unsigned)n.node_id, (unsigned)n.data_rx, (unsigned)n.ping_rx,
                    (unsigned)n.parser.frames_ok, (unsigned)n.parser.crc_errors, (unsigned)n.parser.len_errors,
                    (unsigned)n.q_drop);
    vTaskDelay(pdMS_TO_TICKS(STATUS_PRINT_MS));
  }
}

// ---------------------------------------------------------------- setup / loop
void setup() {
  Serial.begin(115200);                                  // UART0: log qua cong USB (cung chan nap code)
  delay(200);
  Serial.println("\n=== ESP32 Gateway: STM32 UART -> Wi-Fi -> HTTPS -> ThingsBoard ===");

  g_nodes[0].label = "A"; g_nodes[0].ser = &Serial2; g_nodes[0].rx_pin = NODE_A_RX; g_nodes[0].tx_pin = NODE_A_TX;
  g_nodes[1].label = "B"; g_nodes[1].ser = &Serial1; g_nodes[1].rx_pin = NODE_B_RX; g_nodes[1].tx_pin = NODE_B_TX;
  for (auto &n : g_nodes) {
    n.ser->setRxBufferSize(UART_RX_BUFFER);              // phai goi TRUOC begin()
    n.ser->begin(UART_BAUD, SERIAL_8N1, n.rx_pin, n.tx_pin);   // thu tu: baud, config, RX, TX
  }

  g_q_uplink = xQueueCreate(UPLINK_QUEUE_LEN, sizeof(UplinkMsg));
#ifdef TB_SHARED_TOKEN
  Serial.println("[canh bao] secrets.h chua co TB_TOKEN_NODE1/NODE2: 2 node dung chung 1 thiet bi ThingsBoard");
#endif

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");   // gio Viet Nam, de gui xuong STM hien thi

  xTaskCreatePinnedToCore(taskNodeRx, "rxA", 4096, &g_nodes[0], PRIO_NODE_RX, nullptr, 1);
  xTaskCreatePinnedToCore(taskNodeRx, "rxB", 4096, &g_nodes[1], PRIO_NODE_RX, nullptr, 1);
  xTaskCreatePinnedToCore(taskUplink, "uplink", 8192, nullptr, PRIO_UPLINK, nullptr, 1);
  xTaskCreatePinnedToCore(taskSupervisor, "super", 3072, nullptr, PRIO_SUPERVISOR, nullptr, 1);
  xTaskCreatePinnedToCore(taskStatus, "status", 4096, nullptr, PRIO_STATUS, nullptr, 1);
}

void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }         // moi viec nam trong cac task
