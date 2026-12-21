// gw_proto.h - Giao thuc nhi phan STM32 <-> ESP32 Gateway (KHONG phu thuoc Arduino/ESP-IDF).
// Khop voi stm32_node/drivers/gateway_proto.c + app_shared.h:
//   [0xAA 0x55][NODE_ID][TYPE][SEQ][LEN][PAYLOAD<=36B][CRC16_L CRC16_H]
// CRC16 Modbus (init 0xFFFF, poly 0xA001), gui byte thap truoc. So nhieu byte: little-endian.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace gw {

constexpr uint8_t SOF1 = 0xAA;
constexpr uint8_t SOF2 = 0x55;
constexpr uint8_t MSG_DATA = 0x01;
constexpr uint8_t MSG_PING = 0x02;
constexpr uint8_t MSG_PONG = 0x03;
constexpr uint8_t MSG_ACK = 0x04;
constexpr size_t MAX_PAYLOAD = 36;
constexpr size_t FRAME_MAX = 8 + MAX_PAYLOAD;   // 6 header + payload + 2 CRC
constexpr size_t DATA_PAYLOAD_LEN = 30;

// Bit trong online_mask / alarm_mask (giong SENS_BIT_* / ALARM_* trong app_shared.h)
constexpr uint8_t SENS_SHT31 = 1u << 0, SENS_SGP40 = 1u << 1, SENS_BME680 = 1u << 2,
                  SENS_BH1750 = 1u << 3, SENS_ZH03B = 1u << 4, SENS_SENSEAIR = 1u << 5;
constexpr uint8_t ALARM_PM25 = 1u << 0, ALARM_CO2 = 1u << 1, ALARM_TEMP = 1u << 2, ALARM_VOC = 1u << 3;

uint16_t crc16_modbus(const uint8_t *buf, size_t len);

// Dong khung de gui (dung cho ACK / PONG). Tra ve so byte da ghi vao out (>= 8 + len).
size_t build_frame(uint8_t *out, uint8_t node_id, uint8_t type, uint8_t seq,
                   const uint8_t *payload, uint8_t len);

struct Frame {
  uint8_t node_id;
  uint8_t type;
  uint8_t seq;
  uint8_t len;
  uint8_t payload[MAX_PAYLOAD];
};

// Bo phan tich khung theo FSM 9 trang thai, nhan tung byte (giong cach STM32 phan tich ve phia ESP32).
class Parser {
 public:
  // Tra ve true khi vua nhan du mot khung HOP LE (CRC dung) -> out duoc dien.
  bool feed(uint8_t b, Frame &out);
  uint32_t frames_ok = 0, crc_errors = 0, len_errors = 0;

 private:
  enum State : uint8_t { S_SOF1, S_SOF2, S_NODE, S_TYPE, S_SEQ, S_LEN, S_PAYLOAD, S_CRC_L, S_CRC_H };
  State st_ = S_SOF1;
  uint8_t buf_[FRAME_MAX];
  uint8_t len_ = 0, idx_ = 0, crc_l_ = 0;
};

// Payload DATA 30 byte da giai ma. Don vi: x100 = nhan 100 (vd 2531 = 25.31 C).
struct Telemetry {
  uint8_t online_mask, alarm_mask;
  int16_t sht31_temp_x100;     // int16: nhiet do co the am
  uint16_t sht31_rh_x100;
  uint16_t sgp40_sraw;
  int16_t bme680_temp_x100;    // int16
  uint32_t bme680_press_pa;
  uint16_t bme680_hum_x100;
  uint32_t bme680_gas_ohm;
  uint16_t bh1750_lux;
  uint16_t zh03b_pm1, zh03b_pm25, zh03b_pm10;
  uint16_t s8_co2_ppm;
};

// Giai ma payload DATA. false neu len != 30.
bool decode_data(const Frame &f, Telemetry &t);

// Bo gom trung binh cua so cho 1 node (ESP32 giam toc do day len cloud: do day o STM, bao cao thua theo chuan,
// xem docs/timing/PROPOSAL.md). Moi cam bien co bo dem mau rieng: mau luc cam bien offline khong keo trung binh ve 0.
class Aggregator {
 public:
  void reset();
  void add(const Telemetry &t);
  uint16_t samples() const { return n_total_; }
  // Telemetry trung binh (lam tron gan nhat). online_mask = cam bien co it nhat 1 mau trong cua so;
  // alarm_mask = trang thai CUA MAU MOI NHAT (doi trang thai thi ESP32 day ngay, khong doi het cua so).
  // Tra ve false neu cua so rong.
  bool average(Telemetry &out) const;

 private:
  uint16_t n_total_ = 0, n_sht_ = 0, n_sgp_ = 0, n_bme_ = 0, n_bh_ = 0, n_pm_ = 0, n_co2_ = 0;
  int64_t s_sht_t_ = 0, s_sht_rh_ = 0, s_sgp_ = 0, s_bme_t_ = 0, s_bme_p_ = 0, s_bme_h_ = 0, s_bme_g_ = 0;
  int64_t s_lux_ = 0, s_pm1_ = 0, s_pm25_ = 0, s_pm10_ = 0, s_co2_ = 0;
  uint8_t last_alarm_ = 0;
};


// Tao JSON theo ThingsBoard Gateway API: {"Node-01":[{"temperature":25.31,...}]}
// (khong co "ts": server gan thoi gian nhan). Chi dua cam bien co bit trong online_mask.
// Tra ve do dai chuoi, 0 neu buffer khong du.
size_t telemetry_to_json(const Telemetry &t, uint8_t node_id, char *buf, size_t cap);

// Cung noi dung nhung dang phang cho ThingsBoard HTTP Device API (POST /api/v1/<token>/telemetry):
// {"temperature":25.31,...}. Moi node mot thiet bi/token rieng nen khong can khoa "Node-xx".
size_t telemetry_to_json_flat(const Telemetry &t, char *buf, size_t cap);

}  // namespace gw
