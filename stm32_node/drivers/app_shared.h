#ifndef APP_SHARED_H
#define APP_SHARED_H

#include <stdint.h>
#include "rtos.h"

/* ====== Bitmask cảm biến & Cờ RTOS (g_sensor_events) ====== */
#define SENS_BIT_SHT31          (1U << 0)
#define SENS_BIT_SGP40          (1U << 1)
#define SENS_BIT_BME680         (1U << 2)
#define SENS_BIT_BH1750         (1U << 3)
#define SENS_BIT_ZH03B          (1U << 4)
#define SENS_BIT_SENSEAIR       (1U << 5)
#define SENS_ALL_MASK           0x3FU

/* ====== Bitmask Cờ Heartbeat các Task (g_hb_events) ====== */
#define HB_BIT_SHT31            (1U << 0)
#define HB_BIT_SGP40            (1U << 1)
#define HB_BIT_BME680           (1U << 2)
#define HB_BIT_BH1750           (1U << 3)
#define HB_BIT_ZH03B            (1U << 4)
#define HB_BIT_SENSEAIR         (1U << 5)
#define HB_BIT_PACKAGER         (1U << 6)
#define HB_BIT_GATEWAY          (1U << 7)
#define HB_BIT_LCD              (1U << 8)
#define HB_CORE_MASK            ((1U << 6) | (1U << 7) | (1U << 8))

/* ====== Bitmask Cờ Hệ thống (g_sys_events) ====== */
/* 1 = luon bat man hinh (tam thoi, de test); 0 = tu tat den nen sau 60 s */
#define SCREEN_ALWAYS_ON        1

/* Muc VOC tuong doi (so voi nen cua chinh phong): 0 = GOOD, 1 = FAIR, 2 = HIGH */
extern volatile uint8_t g_voc_level;
extern volatile uint32_t g_time_sod;    /* giay trong ngay (gio dia phuong) do ESP32 gui; 0xFFFFFFFF = chua co */
extern volatile uint32_t g_time_at_ms;  /* rtos_now() luc nhan moc gio tren */

#define SYS_EVT_USER_WAKE       (1U << 0)   /* Nút nhấn PA0 (EXTI0) */
#define SYS_EVT_LCD_REFRESH     (1U << 1)   /* Có gói mới cần cập nhật LCD */
#define SYS_EVT_ALARM           (1U << 2)   /* Cảnh báo vượt ngưỡng không khí */
#define SYS_EVT_POWER_SAVE      (1U << 3)   /* Đang tắt màn hình tiết kiệm điện */

/* ====== Cảnh báo ngưỡng (alarm_mask) ====== */
#define ALARM_HIGH_PM25         (1U << 0)   /* PM2.5 > 50 ug/m3 */
#define ALARM_HIGH_CO2          (1U << 1)   /* CO2 > 1000 ppm */
#define ALARM_HIGH_TEMP         (1U << 2)   /* Temp > 38.00 C */
#define ALARM_HIGH_VOC          (1U << 3)   /* SGP40 SRAW > 32000 */

/* ====== Giao thức nhị phân STM32 <-> ESP32 Gateway ====== */
#define PROTO_SOF1              0xAAU
#define PROTO_SOF2              0x55U
#define MSG_TYPE_DATA           0x01U
#define MSG_TYPE_PING           0x02U
#define MSG_TYPE_PONG           0x03U
#define MSG_TYPE_ACK            0x04U

/* Gói dữ liệu đóng gói nội bộ (ném qua Queue_ToMonitor & Queue_ToGateway) */
typedef struct {
    uint32_t timestamp_ms;
    uint8_t  node_id;
    uint8_t  seq;
    uint8_t  online_mask;
    uint8_t  alarm_mask;
    int16_t  sht31_temp_x100;
    uint16_t sht31_rh_x100;
    uint16_t sgp40_sraw;
    int16_t  bme680_temp_x100;
    uint32_t bme680_press_pa;
    uint16_t bme680_hum_x100;
    uint32_t bme680_gas_ohm;
    uint16_t bh1750_lux;
    uint16_t zh03b_pm1;
    uint16_t zh03b_pm25;
    uint16_t zh03b_pm10;
    uint16_t s8_co2_ppm;
} SensorPacket_t;

/* ====== Bảng chẩn đoán toàn hệ thống RTOS (32-bit aligned để ST-Link đọc 1 lần) ====== */
typedef struct {
    /* [0..5] Kernel & Hệ thống */
    uint32_t uptime_ms;             /* [0] */
    uint32_t node_id;               /* [1] 1 hoặc 2 (theo chân PB15) */
    uint32_t ctx_switches;          /* [2] Tổng số lần chuyển ngữ cảnh PendSV */
    uint32_t idle_wfi_count;        /* [3] Số lần CPU ngủ __WFI() tiết kiệm điện */
    uint32_t sys_flags;             /* [4] Cờ hệ thống hiện tại */
    uint32_t iwdg_kicks;            /* [5] Số lần Giám sát kick Watchdog thành công */

    /* [6..12] Bus I2C & Trạng thái cảm biến */
    uint32_t online_mask;           /* [6] Bitmask 6 cảm biến đang sống */
    uint32_t alarm_mask;            /* [7] Bitmask cảnh báo chất lượng không khí */
    uint32_t i2c_found_count;       /* [8] Số thiết bị trên I2C1 */
    uint32_t i2c_found_addrs[4];    /* [9..12] Danh sách địa chỉ I2C */

    /* [13..27] Số liệu 6 cảm biến */
    int32_t  sht31_temp_x100;       /* [13] */
    uint32_t sht31_rh_x100;         /* [14] */
    uint32_t sgp40_sraw;            /* [15] */
    uint32_t bme680_chip_id;        /* [16] */
    int32_t  bme680_temp_x100;      /* [17] */
    uint32_t bme680_press_pa;       /* [18] */
    uint32_t bme680_hum_x100;       /* [19] */
    uint32_t bme680_gas_ohm;        /* [20] */
    uint32_t bh1750_lux;            /* [21] */
    uint32_t zh03b_pm1;             /* [22] */
    uint32_t zh03b_pm25;            /* [23] */
    uint32_t zh03b_pm10;            /* [24] */
    uint32_t zh03b_pkt_ok;          /* [25] */
    uint32_t s8_co2_ppm;            /* [26] */
    uint32_t s8_pkt_ok;             /* [27] */

    /* [28..34] Luồng Đóng gói & Gateway ESP32 (DATA + PING/PONG) */
    uint32_t packed_count;          /* [28] Số gói đã đóng */
    uint32_t gw_data_tx;            /* [29] Số frame DATA đã bắn sang ESP32 */
    uint32_t gw_ack_rx;             /* [30] Số ACK nhận về từ ESP32 */
    uint32_t gw_ping_tx;            /* [31] Số gói PING đã gửi */
    uint32_t gw_pong_rx;            /* [32] Số gói PONG nhận về */
    uint32_t gw_last_rtt_ms;        /* [33] Độ trễ khứ hồi PING->PONG (ms) */
    uint32_t gw_online;             /* [34] 1 = ESP32 Gateway đang phản hồi */

    /* [35..45] Số lượt lập lịch chạy (run_count) của 11 Task RTOS */
    uint32_t task_runs[11];         /* [35..45] ID 0..10 */
} RtosDiag_t;

/* ====== Đối tượng RTOS toàn cục ====== */
extern volatile RtosDiag_t g_diag;
extern SensorPacket_t      g_latest_pkt;

extern rtos_mutex_t g_i2c1_mutex;
extern rtos_event_t g_sensor_events;
extern rtos_event_t g_hb_events;
extern rtos_event_t g_sys_events;
extern rtos_queue_t g_q_monitor;
extern rtos_queue_t g_q_gateway;

/* ====== Prototypes các Task & Hàm tiện ích ====== */
uint16_t crc16_modbus(const uint8_t *buf, uint16_t len);
void     sensors_bus_scan_init(void);

void Task_SHT31(void *arg);
void Task_SGP40(void *arg);
void Task_BME680(void *arg);
void Task_BH1750(void *arg);
void Task_ZH03B(void *arg);
void Task_SenseAir(void *arg);

void Task_Packager(void *arg);
void Task_Monitor(void *arg);
void Task_Gateway(void *arg);
void Task_LCD(void *arg);

#endif
