// Host test cho gw_proto (chay tren may tinh, khong can ESP32):  ./run_test.sh
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../gw_proto.h"

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); g_fail++; } } while (0)

// ---- Ban sao NGUYEN VAN logic dong khung cua STM32 (stm32_node/drivers/gateway_proto.c: gw_send_frame) ----
static uint16_t stm_crc16_modbus(const uint8_t *buf, uint16_t len) {
  uint16_t crc = 0xFFFFU;
  for (uint16_t i = 0; i < len; i++) { crc ^= buf[i];
    for (int b = 0; b < 8; b++) { if (crc & 1U) crc = (uint16_t)((crc >> 1) ^ 0xA001U); else crc >>= 1; } }
  return crc;
}
static size_t stm_frame(uint8_t *frame, uint8_t node, uint8_t type, uint8_t seq, const uint8_t *pl, uint8_t len) {
  frame[0] = 0xAA; frame[1] = 0x55; frame[2] = node; frame[3] = type; frame[4] = seq; frame[5] = len;
  for (uint8_t i = 0; i < len; i++) frame[6U + i] = pl[i];
  uint16_t crc = stm_crc16_modbus(frame, (uint16_t)(6U + len));
  frame[6U + len] = (uint8_t)(crc & 0xFFU); frame[7U + len] = (uint8_t)(crc >> 8);
  return 8U + len;
}
static void put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); }

static void make_payload(uint8_t *pl, int16_t temp) {   // dung bo cuc 30 byte nhu Task_Gateway
  pl[0] = 0x3F; pl[1] = 0x05;
  put16(&pl[2], (uint16_t)temp); put16(&pl[4], 6123); put16(&pl[6], 30000);
  put16(&pl[8], (uint16_t)(int16_t)2610); put32(&pl[10], 101325); put16(&pl[14], 5890);
  put32(&pl[16], 123456); put16(&pl[20], 321); put16(&pl[22], 5); put16(&pl[24], 12);
  put16(&pl[26], 20); put16(&pl[28], 845);
}

int main() {
  // 1. CRC chuan: "123456789" -> 0x4B37 ; vi du Modbus 01 03 00 00 00 0A -> 0xCDC5 (gui C5 CD)
  CHECK(gw::crc16_modbus((const uint8_t *)"123456789", 9) == 0x4B37);
  const uint8_t m[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x0A};
  CHECK(gw::crc16_modbus(m, 6) == 0xCDC5);

  // 2. Khung do code STM dong == khung do gw::build_frame dong (tung byte)
  uint8_t pl[30]; make_payload(pl, 2531);
  uint8_t a[48], b[48];
  size_t na = stm_frame(a, 2, gw::MSG_DATA, 7, pl, 30);
  size_t nb = gw::build_frame(b, 2, gw::MSG_DATA, 7, pl, 30);
  CHECK(na == 38 && nb == 38 && memcmp(a, b, na) == 0);

  // 3. Parser nhan khung STM, co rac phia truoc + 0xAA lap + khung hong CRC + khung dung
  gw::Parser p; gw::Frame f; int got = 0;
  uint8_t stream[200]; size_t n = 0;
  stream[n++] = 0x00; stream[n++] = 0xAA; stream[n++] = 0xAA;      // rac + SOF1 lap
  memcpy(stream + n, a, na); n += na;                               // khung dung #1 (sau 0xAA 0xAA 0x55)
  uint8_t bad[48]; memcpy(bad, a, na); bad[10] ^= 0x01; memcpy(stream + n, bad, na); n += na;  // hong CRC
  uint8_t ping[48]; size_t np = stm_frame(ping, 1, gw::MSG_PING, 9, (const uint8_t *)"\x10\x00\x00\x00", 4);
  memcpy(stream + n, ping, np); n += np;                            // PING hop le
  for (size_t i = 0; i < n; i++) if (p.feed(stream[i], f)) {
    got++;
    if (got == 1) { CHECK(f.type == gw::MSG_DATA && f.node_id == 2 && f.seq == 7 && f.len == 30); }
    if (got == 2) { CHECK(f.type == gw::MSG_PING && f.node_id == 1 && f.seq == 9 && f.len == 4); }
  }
  CHECK(got == 2);
  CHECK(p.crc_errors == 1);

  // 4. LEN qua lon bi loai va parser dong bo lai
  gw::Parser p2; uint8_t oversize[] = {0xAA, 0x55, 1, 1, 0, 200};
  for (uint8_t c : oversize) p2.feed(c, f);
  CHECK(p2.len_errors == 1);
  int got2 = 0; for (size_t i = 0; i < na; i++) if (p2.feed(a[i], f)) got2++;
  CHECK(got2 == 1);

  // 5. Khung LEN=0 (ACK/PONG tu ESP32 gui xuong) 8 byte, STM parser logic: tinh lai bang parser cua ESP
  uint8_t ack[16]; size_t nk = gw::build_frame(ack, 2, gw::MSG_ACK, 7, nullptr, 0);
  CHECK(nk == 8); gw::Parser p3; int g3 = 0; for (size_t i = 0; i < nk; i++) if (p3.feed(ack[i], f)) g3++;
  CHECK(g3 == 1 && f.type == gw::MSG_ACK && f.len == 0);

  // 6. Giai ma + JSON (nhiet do am)
  uint8_t plneg[30]; make_payload(plneg, (int16_t)-525);
  uint8_t fr[48]; size_t nf = stm_frame(fr, 1, gw::MSG_DATA, 3, plneg, 30);
  gw::Parser p4; gw::Telemetry t; bool ok = false;
  for (size_t i = 0; i < nf; i++) if (p4.feed(fr[i], f)) ok = gw::decode_data(f, t);
  CHECK(ok && t.sht31_temp_x100 == -525 && t.bme680_temp_x100 == 2610 && t.bme680_press_pa == 101325);
  CHECK(t.bme680_gas_ohm == 123456 && t.s8_co2_ppm == 845 && t.zh03b_pm25 == 12 && t.online_mask == 0x3F);
  char js[1024]; size_t jl = gw::telemetry_to_json(t, 1, js, sizeof js);
  printf("JSON(%zu): %s\n", jl, js);
  CHECK(jl > 0 && strstr(js, "\"Node-01\":[{") && strstr(js, "\"temperature\":-5.25") &&
        strstr(js, "\"humidity\":61.23") && strstr(js, "\"pressure_hpa\":1013.25") &&
        strstr(js, "\"co2\":845") && strstr(js, "\"alarm_pm25\":true") && strstr(js, "\"alarm_co2\":false"));
  CHECK(js[jl - 1] == '}' && js[jl - 2] == ']' && js[jl - 3] == '}');

  // 7. Cam bien offline khong duoc dua len; buffer nho tra ve 0
  t.online_mask = gw::SENS_SHT31;
  jl = gw::telemetry_to_json(t, 2, js, sizeof js);
  CHECK(jl > 0 && strstr(js, "Node-02") && strstr(js, "temperature") && !strstr(js, "\"co2\":") && !strstr(js, "\"pm25\":") && !strstr(js, "\"lux\":"));
  char tiny[20]; CHECK(gw::telemetry_to_json(t, 2, tiny, sizeof tiny) == 0);

  // 7b. Dang phang cho HTTP Device API: khong co khoa "Node-xx", van dung gia tri va ngoac
  char fj[1024]; size_t fl = gw::telemetry_to_json_flat(t, fj, sizeof fj);
  printf("FLAT(%zu): %s\n", fl, fj);
  CHECK(fl > 0 && fj[0] == '{' && fj[fl - 1] == '}' && !strstr(fj, "Node-") && strstr(fj, "\"temperature\":-5.25"));
  CHECK(gw::telemetry_to_json_flat(t, tiny, sizeof tiny) == 0);


  // 7c. Trung binh cua so: lam tron, nhiet do am, cam bien offline khong keo ve 0, canh bao = mau moi nhat
  {
    gw::Aggregator ag; gw::Telemetry a = {}, o = {};
    CHECK(!ag.average(o));
    a.online_mask = gw::SENS_SHT31 | gw::SENS_ZH03B; a.alarm_mask = 1;
    a.sht31_temp_x100 = -525; a.zh03b_pm25 = 10; ag.add(a);
    a.sht31_temp_x100 = -526; a.zh03b_pm25 = 11; a.alarm_mask = 0; ag.add(a);
    gw::Telemetry b = {}; b.online_mask = gw::SENS_ZH03B; b.zh03b_pm25 = 12; ag.add(b);   // SHT31 offline o mau nay
    CHECK(ag.samples() == 3 && ag.average(o));
    CHECK(o.online_mask == (gw::SENS_SHT31 | gw::SENS_ZH03B));
    CHECK(o.sht31_temp_x100 == -526);              // (-525-526)/2 = -525.5 -> -526 (lam tron ra xa 0), khong bi keo ve 0
    CHECK(o.zh03b_pm25 == 11);                     // (10+11+12)/3
    CHECK(o.alarm_mask == 0);                      // trang thai cua mau moi nhat
    ag.reset(); CHECK(ag.samples() == 0 && !ag.average(o));
  }

  // 8. payload sai do dai bi tu choi
  gw::Frame bad2; bad2.len = 12; CHECK(!gw::decode_data(bad2, t));

  printf(g_fail ? "\n%d CHECK FAILED\n" : "\nALL CHECKS PASSED\n", g_fail);
  return g_fail ? 1 : 0;
}
