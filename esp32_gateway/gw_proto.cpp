// gw_proto.cpp - xem gw_proto.h. Chi dung C/C++ chuan de test duoc tren may tinh.
#include "gw_proto.h"

#include <stdarg.h>
#include <stdio.h>

namespace gw {

uint16_t crc16_modbus(const uint8_t *buf, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= buf[i];
    for (int b = 0; b < 8; b++) crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
  }
  return crc;
}

size_t build_frame(uint8_t *out, uint8_t node_id, uint8_t type, uint8_t seq,
                   const uint8_t *payload, uint8_t len) {
  if (len > MAX_PAYLOAD) len = MAX_PAYLOAD;
  out[0] = SOF1;
  out[1] = SOF2;
  out[2] = node_id;
  out[3] = type;
  out[4] = seq;
  out[5] = len;
  for (uint8_t i = 0; i < len; i++) out[6 + i] = payload[i];
  uint16_t crc = crc16_modbus(out, 6u + len);
  out[6 + len] = (uint8_t)(crc & 0xFF);
  out[7 + len] = (uint8_t)(crc >> 8);
  return 8u + len;
}

bool Parser::feed(uint8_t b, Frame &out) {
  switch (st_) {
    case S_SOF1:
      if (b == SOF1) { buf_[0] = b; st_ = S_SOF2; }
      break;
    case S_SOF2:
      if (b == SOF2) { buf_[1] = b; st_ = S_NODE; }
      else st_ = (b == SOF1) ? S_SOF2 : S_SOF1;   // gap 0xAA 0xAA 0x55: van dong bo duoc
      break;
    case S_NODE: buf_[2] = b; st_ = S_TYPE; break;
    case S_TYPE: buf_[3] = b; st_ = S_SEQ; break;
    case S_SEQ:  buf_[4] = b; st_ = S_LEN; break;
    case S_LEN:
      buf_[5] = b;
      if (b > MAX_PAYLOAD) { len_errors++; st_ = S_SOF1; break; }
      len_ = b;
      idx_ = 0;
      st_ = len_ ? S_PAYLOAD : S_CRC_L;
      break;
    case S_PAYLOAD:
      buf_[6 + idx_++] = b;
      if (idx_ == len_) st_ = S_CRC_L;
      break;
    case S_CRC_L: crc_l_ = b; st_ = S_CRC_H; break;
    case S_CRC_H: {
      st_ = S_SOF1;
      uint16_t calc = crc16_modbus(buf_, 6u + len_);
      uint16_t recv = (uint16_t)(crc_l_ | ((uint16_t)b << 8));
      if (calc != recv) { crc_errors++; break; }
      out.node_id = buf_[2];
      out.type = buf_[3];
      out.seq = buf_[4];
      out.len = len_;
      for (uint8_t i = 0; i < len_; i++) out.payload[i] = buf_[6 + i];
      frames_ok++;
      return true;
    }
  }
  return false;
}

static uint16_t rd_u16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd_u32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

bool decode_data(const Frame &f, Telemetry &t) {
  if (f.len != DATA_PAYLOAD_LEN) return false;
  const uint8_t *p = f.payload;
  t.online_mask = p[0];
  t.alarm_mask = p[1];
  t.sht31_temp_x100 = (int16_t)rd_u16(&p[2]);
  t.sht31_rh_x100 = rd_u16(&p[4]);
  t.sgp40_sraw = rd_u16(&p[6]);
  t.bme680_temp_x100 = (int16_t)rd_u16(&p[8]);
  t.bme680_press_pa = rd_u32(&p[10]);
  t.bme680_hum_x100 = rd_u16(&p[14]);
  t.bme680_gas_ohm = rd_u32(&p[16]);
  t.bh1750_lux = rd_u16(&p[20]);
  t.zh03b_pm1 = rd_u16(&p[22]);
  t.zh03b_pm25 = rd_u16(&p[24]);
  t.zh03b_pm10 = rd_u16(&p[26]);
  t.s8_co2_ppm = rd_u16(&p[28]);
  return true;
}

// ---- JSON writer nho (khong dung float, khop quy uoc "so nguyen / fixed-point" cua du an) ----
namespace {
struct Writer {
  char *b;
  size_t cap, n;
  bool first, overflow;
  Writer(char *buf, size_t c) : b(buf), cap(c), n(0), first(true), overflow(false) {}
  void raw(const char *fmt, ...) {
    if (overflow) return;
    va_list ap;
    va_start(ap, fmt);
    int w = vsnprintf(b + n, cap - n, fmt, ap);
    va_end(ap);
    if (w < 0 || (size_t)w >= cap - n) overflow = true; else n += (size_t)w;
  }
  void key(const char *k) { raw(first ? "\"%s\":" : ",\"%s\":", k); first = false; }
  void u(const char *k, unsigned long v) { key(k); raw("%lu", v); }
  void x100(const char *k, long v) {            // v da nhan 100 -> in "a.bc"
    key(k);
    unsigned long a = (unsigned long)(v < 0 ? -v : v);
    raw("%s%lu.%02lu", v < 0 ? "-" : "", a / 100, a % 100);
  }
  void flag(const char *k, bool v) { key(k); raw(v ? "true" : "false"); }
};
}  // namespace

namespace {
// Phan "gia tri" cua mot ban tin telemetry: "k":v,... (khong co ngoac ngoai). Chi cam bien co bit trong online_mask.
void write_values(Writer &w, const Telemetry &t) {
  if (t.online_mask & SENS_SHT31)    { w.x100("temperature", t.sht31_temp_x100); w.x100("humidity", t.sht31_rh_x100); }
  if (t.online_mask & SENS_SGP40)    { w.u("voc_raw", t.sgp40_sraw); }
  if (t.online_mask & SENS_BME680)   {
    w.x100("bme_temperature", t.bme680_temp_x100);
    w.x100("pressure_hpa", (long)t.bme680_press_pa);   // Pa = hPa x 100
    w.x100("bme_humidity", t.bme680_hum_x100);
    w.u("gas_ohm", t.bme680_gas_ohm);
  }
  if (t.online_mask & SENS_BH1750)   { w.u("lux", t.bh1750_lux); }
  if (t.online_mask & SENS_ZH03B)    { w.u("pm1", t.zh03b_pm1); w.u("pm25", t.zh03b_pm25); w.u("pm10", t.zh03b_pm10); }
  if (t.online_mask & SENS_SENSEAIR) { w.u("co2", t.s8_co2_ppm); }
  w.u("online_mask", t.online_mask);
  w.flag("alarm_pm25", t.alarm_mask & ALARM_PM25);
  w.flag("alarm_co2", t.alarm_mask & ALARM_CO2);
  w.flag("alarm_temp", t.alarm_mask & ALARM_TEMP);
  w.flag("alarm_voc", t.alarm_mask & ALARM_VOC);
}
}  // namespace

size_t telemetry_to_json(const Telemetry &t, uint8_t node_id, char *buf, size_t cap) {
  Writer w(buf, cap);
  w.raw("{\"Node-%02u\":[{", (unsigned)node_id);
  write_values(w, t);
  w.raw("}]}");
  return w.overflow ? 0 : w.n;
}

size_t telemetry_to_json_flat(const Telemetry &t, char *buf, size_t cap) {
  Writer w(buf, cap);
  w.raw("{");
  write_values(w, t);
  w.raw("}");
  return w.overflow ? 0 : w.n;
}


// ---------------------------------------------------------------- Aggregator (trung binh cua so)
namespace {
int64_t div_round(int64_t sum, uint16_t n) {          // chia lam tron gan nhat, dung ca so am
  return (sum >= 0 ? sum + n / 2 : sum - n / 2) / n;
}
}  // namespace

void Aggregator::reset() { *this = Aggregator(); }

void Aggregator::add(const Telemetry &t) {
  n_total_++;
  last_alarm_ = t.alarm_mask;
  if (t.online_mask & SENS_SHT31)    { n_sht_++; s_sht_t_ += t.sht31_temp_x100; s_sht_rh_ += t.sht31_rh_x100; }
  if (t.online_mask & SENS_SGP40)    { n_sgp_++; s_sgp_ += t.sgp40_sraw; }
  if (t.online_mask & SENS_BME680)   { n_bme_++; s_bme_t_ += t.bme680_temp_x100; s_bme_p_ += t.bme680_press_pa;
                                       s_bme_h_ += t.bme680_hum_x100; s_bme_g_ += t.bme680_gas_ohm; }
  if (t.online_mask & SENS_BH1750)   { n_bh_++; s_lux_ += t.bh1750_lux; }
  if (t.online_mask & SENS_ZH03B)    { n_pm_++; s_pm1_ += t.zh03b_pm1; s_pm25_ += t.zh03b_pm25; s_pm10_ += t.zh03b_pm10; }
  if (t.online_mask & SENS_SENSEAIR) { n_co2_++; s_co2_ += t.s8_co2_ppm; }
}

bool Aggregator::average(Telemetry &o) const {
  if (n_total_ == 0) return false;
  o = Telemetry();
  o.alarm_mask = last_alarm_;
  if (n_sht_) { o.online_mask |= SENS_SHT31; o.sht31_temp_x100 = (int16_t)div_round(s_sht_t_, n_sht_); o.sht31_rh_x100 = (uint16_t)div_round(s_sht_rh_, n_sht_); }
  if (n_sgp_) { o.online_mask |= SENS_SGP40; o.sgp40_sraw = (uint16_t)div_round(s_sgp_, n_sgp_); }
  if (n_bme_) {
    o.online_mask |= SENS_BME680;
    o.bme680_temp_x100 = (int16_t)div_round(s_bme_t_, n_bme_);
    o.bme680_press_pa = (uint32_t)div_round(s_bme_p_, n_bme_);
    o.bme680_hum_x100 = (uint16_t)div_round(s_bme_h_, n_bme_);
    o.bme680_gas_ohm = (uint32_t)div_round(s_bme_g_, n_bme_);
  }
  if (n_bh_)  { o.online_mask |= SENS_BH1750; o.bh1750_lux = (uint16_t)div_round(s_lux_, n_bh_); }
  if (n_pm_)  { o.online_mask |= SENS_ZH03B; o.zh03b_pm1 = (uint16_t)div_round(s_pm1_, n_pm_); o.zh03b_pm25 = (uint16_t)div_round(s_pm25_, n_pm_); o.zh03b_pm10 = (uint16_t)div_round(s_pm10_, n_pm_); }
  if (n_co2_) { o.online_mask |= SENS_SENSEAIR; o.s8_co2_ppm = (uint16_t)div_round(s_co2_, n_co2_); }
  return true;
}

}  // namespace gw
