// gateway_sim.cpp - mo phong gateway tren may tinh (khong can phan cung).
// Dung NGUYEN VAN code that: ../../esp32_gateway/gw_proto.cpp (Parser, Aggregator, telemetry_to_json*, build_frame).
// Phan "STM32" dong khung theo ban sao logic gw_send_frame (nhu esp32_gateway/test/test_proto.cpp).
// Logic onFrame()/taskUplink()/taskStatus() chep tu esp32_gateway.ino, cung dinh dang dong log; chi thay:
//   - millis()  -> dong ho mo phong;  - xQueue -> hang doi tuan tu;  - HTTP POST -> stub tra ve 200;  - Wi-Fi/NTP -> gia tri co dinh.
// Build/chay: c++ -std=c++11 -I../../esp32_gateway gateway_sim.cpp ../../esp32_gateway/gw_proto.cpp -o gateway_sim && ./gateway_sim
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <vector>
#include <algorithm>
#include "gw_proto.h"

static const uint32_t CLOUD_PUSH_MS = 16000, STATUS_PRINT_MS = 5000, NODE_OFFLINE_MS = 9000;

// ---- STM32: dong khung giong gw_send_frame (stm32_node/drivers/gateway_proto.c)
static uint16_t stm_crc(const uint8_t *b, uint16_t n) {
  uint16_t c = 0xFFFF; for (uint16_t i = 0; i < n; i++) { c ^= b[i]; for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1; } return c;
}
static size_t stm_frame(uint8_t *f, uint8_t node, uint8_t type, uint8_t seq, const uint8_t *pl, uint8_t len) {
  f[0] = 0xAA; f[1] = 0x55; f[2] = node; f[3] = type; f[4] = seq; f[5] = len;
  for (uint8_t i = 0; i < len; i++) f[6 + i] = pl[i];
  uint16_t c = stm_crc(f, 6 + len); f[6 + len] = (uint8_t)c; f[7 + len] = (uint8_t)(c >> 8); return 8u + len;
}
static void p16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void p32(uint8_t *p, uint32_t v) { p16(p, (uint16_t)v); p16(p + 2, (uint16_t)(v >> 16)); }

struct Sample { uint8_t online, alarm; int16_t temp; uint16_t rh, sraw, lux, pm1, pm25, pm10, co2; };
// Bo cuc payload 30 byte nhu Task_Gateway (xem Phu luc B cua bao cao)
static void make_payload(uint8_t *pl, const Sample &s) {
  memset(pl, 0, 30); pl[0] = s.online; pl[1] = s.alarm;
  p16(pl + 2, (uint16_t)s.temp); p16(pl + 4, s.rh); p16(pl + 6, s.sraw);   // SHT31 T, RH ; SGP40 SRAW  (BME680: offset 8..19 = 0, offline)
  p16(pl + 20, s.lux); p16(pl + 22, s.pm1); p16(pl + 24, s.pm25); p16(pl + 26, s.pm10); p16(pl + 28, s.co2);
}

struct Node {
  Node(const char *l, uint8_t i) : label(l), id(i) {}
  const char *label; uint8_t id; gw::Parser parser; bool online = false; uint32_t last_rx = 0;
  uint32_t data_rx = 0, ping_rx = 0, q_drop = 0, node_id_seen = 0;
};
struct UplinkMsg { uint8_t node_id; gw::Telemetry t; };
static Node A("A", 2), B("B", 1);
static std::vector<UplinkMsg> q;                 // thay xQueue
static uint32_t now_ms = 0;
static unsigned pub_ok = 0, pub_fail = 0; static int last_http = 0;
static unsigned reply_ok = 0, reply_bad = 0;

static void send_reply(Node &n, uint8_t type, const gw::Frame &req) {
  uint8_t out[gw::FRAME_MAX]; uint8_t pl[4]; uint8_t plen = 0;
  uint32_t sod = (now_ms / 1000) % 86400; p32(pl, sod); plen = 4;     // giong sendReply: giay-trong-ngay (NTP) kem theo
  size_t len = gw::build_frame(out, req.node_id, type, req.seq, pl, plen);
  gw::Parser p; gw::Frame f; bool got = false;                         // phia STM: kiem tra phan hoi nhan duoc hop le
  for (size_t i = 0; i < len; i++) if (p.feed(out[i], f)) got = (f.seq == req.seq && f.node_id == req.node_id && f.type == type);
  got ? reply_ok++ : reply_bad++;
}

static void on_frame(Node &n, const gw::Frame &f) {
  n.last_rx = now_ms; n.node_id_seen = f.node_id;
  if (!n.online) { n.online = true; printf("[node %s] ONLINE (NODE_ID=%u)\n", n.label, f.node_id); }
  switch (f.type) {
    case gw::MSG_DATA: {
      gw::Telemetry t; if (!gw::decode_data(f, t)) break;
      n.data_rx++;
      char js[640]; size_t jl = gw::telemetry_to_json(t, f.node_id, js, sizeof js);
      printf("[%lu ms][node %s] DATA seq=%u -> %s\n", (unsigned long)now_ms, n.label, f.seq, jl ? js : "(json overflow)");
      send_reply(n, gw::MSG_ACK, f);
      q.push_back(UplinkMsg{f.node_id, t});
      break;
    }
    case gw::MSG_PING:
      n.ping_rx++;
      printf("[%lu ms][node %s] PING seq=%u -> PONG\n", (unsigned long)now_ms, n.label, f.seq);
      send_reply(n, gw::MSG_PONG, f);
      break;
    default: break;
  }
}

// ---- taskUplink (chep tu .ino; POST la stub tra 200)
static gw::Aggregator agg[2]; static uint32_t last_push[2] = {0, 0}; static uint8_t last_alarm[2] = {0, 0}; static bool pushed_once[2] = {false, false};
static void uplink_drain() {
  for (auto &m : q) {
    int i = (m.node_id == 2) ? 1 : 0;
    agg[i].add(m.t);
    bool alarm_changed = pushed_once[i] && (m.t.alarm_mask != last_alarm[i]);
    bool due = !pushed_once[i] || (now_ms - last_push[i]) >= CLOUD_PUSH_MS;
    if (!due && !alarm_changed) continue;
    gw::Telemetry avg; uint16_t n = agg[i].samples(); bool ok_avg = agg[i].average(avg);
    agg[i].reset(); last_push[i] = now_ms; last_alarm[i] = m.t.alarm_mask; pushed_once[i] = true;
    if (!ok_avg) continue;
    char js[512]; size_t len = gw::telemetry_to_json_flat(avg, js, sizeof js);
    int code = len ? 200 : -100;                         // STUB: HTTP POST gia dinh thanh cong
    last_http = code;
    if (code == 200) { pub_ok++; printf("[cloud] node %u push %u mau%s\n", (unsigned)m.node_id, (unsigned)n, alarm_changed ? " (canh bao doi)" : ""); }
    else pub_fail++;
  }
  q.clear();
}

static void status_print() {
  printf("[status] wifi=OK http_last=%d pub_ok=%u pub_fail=%u\n", last_http, pub_ok, pub_fail);
  printf("  ntp=OK epoch=%ld\n", 1766390000L + (long)(now_ms / 1000));
  for (Node *n : {&A, &B})
    printf("  node %s: %s id=%u data=%u ping=%u frames_ok=%u crc_err=%u len_err=%u q_drop=%u\n", n->label,
           n->online ? "ONLINE" : "offline", (unsigned)n->node_id_seen, n->data_rx, n->ping_rx,
           n->parser.frames_ok, n->parser.crc_errors, n->parser.len_errors, n->q_drop);
}

// ---- lich su kien
struct Ev { uint32_t t; int node; uint8_t type; uint8_t seq; Sample s; };
int main() {
  std::vector<Ev> ev;
  // Node 2 (A): DATA, khoang cach lay tu log thuc: 3982/4118/3979 ms lap lai; PING moi ~3 s.
  const uint32_t gaps[3] = {3982, 4118, 3979};
  uint32_t t = 26363; uint8_t seq = 40;
  for (int k = 0; t < 70000; k++) {
    Sample s = {0x3B, 0, (int16_t)(2042 + (k % 3) - 1), (uint16_t)(4926 + (k % 4) * 3), (uint16_t)(31061 + (k % 5) * 9), 0,
                (uint16_t)35, (uint16_t)(43 + (k % 2)), (uint16_t)48, (uint16_t)(582 + (k % 4) * 2)};
    s.lux = (uint16_t)(227 + (k % 3));
    if (k >= 9) { s.co2 = (uint16_t)(1020 + 8 * (k - 9)); s.alarm = gw::ALARM_CO2; }   // kich ban: CO2 vuot nguong tu mau thu 10
    ev.push_back(Ev{t, 0, gw::MSG_DATA, seq++, s}); t += gaps[k % 3];
  }
  uint8_t ps = 20; for (uint32_t pt = 26363 - 1000; pt < 70000; pt += 3000) ev.push_back(Ev{pt, 0, gw::MSG_PING, ps++, Sample{}});
  // Node 1 (B): DATA moi ~4 s (online_mask = 0: khong co cam bien that), PING moi ~3 s
  uint8_t sb = 100; for (uint32_t bt = 26900; bt < 70000; bt += 4000) { Sample s = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}; ev.push_back(Ev{bt, 1, gw::MSG_DATA, sb++, s}); }
  uint8_t pb = 60; for (uint32_t pt = 25700; pt < 70000; pt += 3000) ev.push_back(Ev{pt, 1, gw::MSG_PING, pb++, Sample{}});
  std::stable_sort(ev.begin(), ev.end(), [](const Ev &a, const Ev &b) { return a.t < b.t; });

  printf("# [MO PHONG tren may tinh] gw_proto.cpp that + logic onFrame/taskUplink/taskStatus chep tu esp32_gateway.ino\n");
  printf("# STM32 gia lap bang ban sao gw_send_frame; HTTP POST la stub (tra 200); Wi-Fi/NTP la gia tri co dinh. Khong phai log noi tiep tu board.\n");
  uint32_t next_status = 30000;
  for (const Ev &e : ev) {
    while (next_status <= e.t) { now_ms = next_status; uplink_drain(); status_print(); next_status += STATUS_PRINT_MS; }
    now_ms = e.t;
    uint8_t pl[30], fr[48]; size_t n;
    if (e.type == gw::MSG_DATA) { make_payload(pl, e.s); n = stm_frame(fr, e.node == 0 ? 2 : 1, e.type, e.seq, pl, 30); }
    else { uint8_t pp[4] = {0, 0, 0, 0}; p32(pp, e.t); n = stm_frame(fr, e.node == 0 ? 2 : 1, e.type, e.seq, pp, 4); }
    Node &nd = e.node == 0 ? A : B; gw::Frame f;
    for (size_t i = 0; i < n; i++) if (nd.parser.feed(fr[i], f)) on_frame(nd, f);
    uplink_drain();
  }
  fprintf(stderr, "replies ok=%u bad=%u\n", reply_ok, reply_bad);
  return 0;
}
