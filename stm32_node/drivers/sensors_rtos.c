#include "stm32f103_regs.h"
#include "app_shared.h"

static uint8_t s_addr_sht31  = 0U;
static uint8_t s_addr_sgp40  = 0U;
static uint8_t s_addr_bme680 = 0U;
static uint8_t s_addr_bh1750 = 0U;

/* Raw ticks SHT31 chia sẻ sang Task_SGP40 để bù nhiệt/ẩm chính xác */
static volatile uint16_t s_shared_t_ticks  = 0x6666U; /* 25°C */
static volatile uint16_t s_shared_rh_ticks = 0x8000U; /* 50%RH */

/* Hệ số hiệu chuẩn BME680 */
static struct {
    uint16_t par_t1;  int16_t par_t2;  int8_t par_t3;
    uint16_t par_p1;  int16_t par_p2;  int8_t par_p3;
    int16_t  par_p4;  int16_t par_p5;  int8_t par_p6;
    int8_t   par_p7;  int16_t par_p8;  int16_t par_p9; uint8_t par_p10;
    uint16_t par_h1;  uint16_t par_h2; int8_t par_h3;
    int8_t   par_h4;  int8_t par_h5;   uint8_t par_h6; int8_t par_h7;
    int8_t   par_g1;  int16_t par_g2;  int8_t par_g3;
    int32_t  t_fine;
    uint8_t  calib_ok;
} s_bme;

static uint8_t sensirion_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFFU;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 0x80U) crc = (uint8_t)((crc << 1) ^ 0x31U);
            else             crc <<= 1;
        }
    }
    return crc;
}

uint16_t crc16_modbus(const uint8_t *buf, uint16_t len) {
    uint16_t crc = 0xFFFFU;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= buf[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 1U) crc = (uint16_t)((crc >> 1) ^ 0xA001U);
            else          crc >>= 1;
        }
    }
    return crc;
}

/* Quét bus I2C1 lúc khởi động (ghi nhận mọi địa chỉ đang cắm, đồng thời giữ địa chỉ mặc định để plug-and-play) */
/* ====== Danh gia VOC tuong doi: SRAW cang GIAM so voi nen cua phong thi VOC cang CAO ======
 * (SGP40: khong khi sach ~ SRAW cao, co VOC -> SRAW tut). Day la heuristic don gian,
 * khong phai Sensirion VOC Index. Nen duoc hoc cham (~10 phut), 2 phut dau hoc nhanh. */
volatile uint8_t g_voc_level = 0;
static int32_t  s_voc_base_x16 = 0;
static uint32_t s_voc_n = 0;

static void voc_update(uint32_t sraw) {
    int32_t x16 = (int32_t)(sraw << 4);
    if (s_voc_n == 0U) s_voc_base_x16 = x16;
    int32_t div = (s_voc_n < 120U) ? 20 : 600;
    s_voc_base_x16 += (x16 - s_voc_base_x16) / div;
    s_voc_n++;

    int32_t base = s_voc_base_x16 >> 4;
    int32_t drop_pct = (base > 0) ? (((base - (int32_t)sraw) * 100) / base) : 0;
    if (s_voc_n < 120U)      g_voc_level = 0;      /* dang lam nong / hoc nen */
    else if (drop_pct >= 15) g_voc_level = 2;
    else if (drop_pct >= 7)  g_voc_level = 1;
    else                     g_voc_level = 0;
}

void sensors_bus_scan_init(void) {
    uint8_t *addr_bytes = (uint8_t *)g_diag.i2c_found_addrs;
    uint32_t cnt = 0;

    for (uint8_t addr = 0x03U; addr <= 0x77U; addr++) {
        if (i2c1_probe(addr)) {
            if (cnt < 16U) addr_bytes[cnt] = addr;
            cnt++;
            if (addr == 0x44U || addr == 0x45U) s_addr_sht31  = addr;
            if (addr == 0x59U)                  s_addr_sgp40  = addr;
            if (addr == 0x76U || addr == 0x77U) s_addr_bme680 = addr;
            if (addr == 0x23U || addr == 0x5CU) s_addr_bh1750 = addr;
        }
    }
    g_diag.i2c_found_count = cnt;
}

/* =========================================================================
 * TASK 1: Task_SHT31 (Periodic 1000 ms)
 * Ưu điểm RTOS: Nhả Mutex I2C1 trong 20 ms chờ ADC SHT31 để task khác dùng bus!
 * ========================================================================= */
void Task_SHT31(void *arg) {
    (void)arg;
    uint8_t probe_div = 0;
    uint8_t fail_cnt  = 0;
    uint32_t last_wake = rtos_now();

    while (1) {
        if (!s_addr_sht31 && (++probe_div >= 3U)) {
            probe_div = 0;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                if (i2c1_probe(0x44U))      s_addr_sht31 = 0x44U;
                else if (i2c1_probe(0x45U)) s_addr_sht31 = 0x45U;
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
        }
        int ok = -1;
        if (s_addr_sht31 && rtos_mutex_lock(&g_i2c1_mutex, 100)) {
            uint8_t cmd[2] = {0x24U, 0x00U};
            ok = i2c1_write(s_addr_sht31, cmd, 2);
            rtos_mutex_unlock(&g_i2c1_mutex);
        }

        uint8_t success = 0;
        if (ok == 0) {
            rtos_delay(20); /* Nhường CPU & Bus I2C1 suốt 20 ms! */
            uint8_t d[6];
            int rd = -1;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                rd = i2c1_read(s_addr_sht31, d, 6);
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
            if (rd == 0 &&
                sensirion_crc8(&d[0], 2) == d[2] &&
                sensirion_crc8(&d[3], 2) == d[5]) {
                uint16_t t_ticks  = (uint16_t)(((uint16_t)d[0] << 8) | d[1]);
                uint16_t rh_ticks = (uint16_t)(((uint16_t)d[3] << 8) | d[4]);
                s_shared_t_ticks  = t_ticks;
                s_shared_rh_ticks = rh_ticks;

                g_diag.sht31_temp_x100 = -4500 + (int32_t)(((uint32_t)t_ticks * 17500U) / 65535U);
                g_diag.sht31_rh_x100   = ((uint32_t)rh_ticks * 10000U) / 65535U;
                g_diag.online_mask    |= SENS_BIT_SHT31;
                rtos_event_set(&g_sensor_events, SENS_BIT_SHT31);
                fail_cnt = 0;
                success  = 1;
            }
        }

        /* Nếu SHT31 kẹt/nhiễu 3 chu kỳ liên tiếp -> tự gọi Bus Recovery + Soft Reset 0x30A2! */
        if (s_addr_sht31 && !success && (++fail_cnt >= 3U)) {
            fail_cnt = 0;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                i2c1_recover();
                uint8_t rst[2] = {0x30U, 0xA2U};
                (void)i2c1_write(s_addr_sht31, rst, 2);
                if (!i2c1_probe(s_addr_sht31)) {
                    s_addr_sht31 = 0;
                    g_diag.online_mask &= ~SENS_BIT_SHT31;
                }
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
        }

        rtos_event_set(&g_hb_events, HB_BIT_SHT31);
        rtos_delay_until(&last_wake, 1000U);
    }
}

/* =========================================================================
 * TASK 2: Task_SGP40 (Periodic đúng 1000 ms = 1 Hz chuẩn Sensirion VOC)
 * ========================================================================= */
void Task_SGP40(void *arg) {
    (void)arg;
    uint8_t probe_div = 0;
    uint32_t last_wake = rtos_now();

    while (1) {
        if (!s_addr_sgp40 && (++probe_div >= 3U)) {
            probe_div = 0;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                if (i2c1_probe(0x59U)) s_addr_sgp40 = 0x59U;
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
        }
        uint16_t rh = s_shared_rh_ticks;
        uint16_t t  = s_shared_t_ticks;
        uint8_t cmd[8];
        cmd[0] = 0x26U; cmd[1] = 0x0FU;
        cmd[2] = (uint8_t)(rh >> 8); cmd[3] = (uint8_t)rh;
        cmd[4] = sensirion_crc8(&cmd[2], 2);
        cmd[5] = (uint8_t)(t >> 8);  cmd[6] = (uint8_t)t;
        cmd[7] = sensirion_crc8(&cmd[5], 2);

        int ok = -1;
        if (s_addr_sgp40 && rtos_mutex_lock(&g_i2c1_mutex, 100)) {
            ok = i2c1_write(s_addr_sgp40, cmd, 8);
            rtos_mutex_unlock(&g_i2c1_mutex);
        }

        if (ok == 0) {
            rtos_delay(35); /* Nhường CPU 35 ms chờ heater SGP40 */
            uint8_t d[3];
            int rd = -1;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                rd = i2c1_read(s_addr_sgp40, d, 3);
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
            if (rd == 0 && sensirion_crc8(&d[0], 2) == d[2]) {
                g_diag.sgp40_sraw   = ((uint32_t)d[0] << 8) | d[1];
                voc_update(g_diag.sgp40_sraw);
                g_diag.online_mask |= SENS_BIT_SGP40;
                rtos_event_set(&g_sensor_events, SENS_BIT_SGP40);
            }
        }

        rtos_event_set(&g_hb_events, HB_BIT_SGP40);
        rtos_delay_until(&last_wake, 1000U);
    }
}

/* =========================================================================
 * TASK 3: Task_BME680 (Periodic 3000 ms - Tự động dò cả 0x76 và 0x77!)
 * ========================================================================= */
static int bme680_try_calib(uint8_t addr) {
    uint8_t reg = 0xD0U, id = 0;
    if (i2c1_write_read(addr, &reg, 1, &id, 1) < 0) return 0;
    g_diag.bme680_chip_id = id;
    if (id != 0x61U) return 0;

    uint8_t c1[25], c2[16];
    reg = 0x89U;
    if (i2c1_write_read(addr, &reg, 1, c1, 25) < 0) return 0;
    reg = 0xE1U;
    if (i2c1_write_read(addr, &reg, 1, c2, 16) < 0) return 0;

    s_bme.par_t2  = (int16_t)(((uint16_t)c1[2]  << 8) | c1[1]);
    s_bme.par_t3  = (int8_t)c1[3];
    s_bme.par_p1  = (uint16_t)(((uint16_t)c1[6]  << 8) | c1[5]);
    s_bme.par_p2  = (int16_t)(((uint16_t)c1[8]  << 8) | c1[7]);
    s_bme.par_p3  = (int8_t)c1[9];
    s_bme.par_p4  = (int16_t)(((uint16_t)c1[12] << 8) | c1[11]);
    s_bme.par_p5  = (int16_t)(((uint16_t)c1[14] << 8) | c1[13]);
    s_bme.par_p7  = (int8_t)c1[15];
    s_bme.par_p6  = (int8_t)c1[16];
    s_bme.par_p8  = (int16_t)(((uint16_t)c1[20] << 8) | c1[19]);
    s_bme.par_p9  = (int16_t)(((uint16_t)c1[22] << 8) | c1[21]);
    s_bme.par_p10 = c1[23];

    s_bme.par_h2  = (uint16_t)(((uint16_t)c2[0] << 4) | (c2[1] >> 4));
    s_bme.par_h1  = (uint16_t)(((uint16_t)c2[2] << 4) | (c2[1] & 0x0FU));
    s_bme.par_h3  = (int8_t)c2[3];
    s_bme.par_h4  = (int8_t)c2[4];
    s_bme.par_h5  = (int8_t)c2[5];
    s_bme.par_h6  = c2[6];
    s_bme.par_h7  = (int8_t)c2[7];
    s_bme.par_t1  = (uint16_t)(((uint16_t)c2[9] << 8) | c2[8]);
    s_bme.par_g2  = (int16_t)(((uint16_t)c2[12] << 8) | c2[11]);
    s_bme.par_g1  = (int8_t)c2[13];
    s_bme.par_g3  = (int8_t)c2[14];

    s_bme.calib_ok = 1;
    return 1;
}

void Task_BME680(void *arg) {
    (void)arg;
    uint8_t probe_div = 0;
    uint32_t last_wake = rtos_now();

    while (1) {
        if (!s_addr_bme680 && (++probe_div >= 2U)) {
            probe_div = 0;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                if (i2c1_probe(0x76U))      s_addr_bme680 = 0x76U;
                else if (i2c1_probe(0x77U)) s_addr_bme680 = 0x77U;
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
        }
        if (s_addr_bme680 && !s_bme.calib_ok) {
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                (void)bme680_try_calib(s_addr_bme680);
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
        }

        if (s_bme.calib_ok) {
            int trig_ok = -1;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                uint8_t c1[2] = {0x72U, 0x01U};
                uint8_t c2[2] = {0x5AU, 0x59U};
                uint8_t c3[2] = {0x64U, 0x59U};
                uint8_t c4[2] = {0x71U, 0x10U};
                uint8_t c5[2] = {0x74U, 0x55U};
                (void)i2c1_write(s_addr_bme680, c1, 2);
                (void)i2c1_write(s_addr_bme680, c2, 2);
                (void)i2c1_write(s_addr_bme680, c3, 2);
                (void)i2c1_write(s_addr_bme680, c4, 2);
                trig_ok = i2c1_write(s_addr_bme680, c5, 2);
                rtos_mutex_unlock(&g_i2c1_mutex);
            }

            if (trig_ok == 0) {
                rtos_delay(180); /* Nhường CPU suốt 180 ms chờ heater BME680! */
                uint8_t reg = 0x1DU, d[15];
                int rd = -1;
                if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                    rd = i2c1_write_read(s_addr_bme680, &reg, 1, d, 15);
                    rtos_mutex_unlock(&g_i2c1_mutex);
                }
                if (rd == 0) {
                    uint32_t press_adc = ((uint32_t)d[2] << 12) | ((uint32_t)d[3] << 4) | (d[4] >> 4);
                    uint32_t temp_adc  = ((uint32_t)d[5] << 12) | ((uint32_t)d[6] << 4) | (d[7] >> 4);
                    uint32_t hum_adc   = ((uint32_t)d[8] << 8)  | d[9];
                    uint16_t gas_adc   = (uint16_t)(((uint16_t)d[13] << 2) | (d[14] >> 6));
                    uint8_t  gas_range = d[14] & 0x0FU;

                    int32_t v1 = ((int32_t)temp_adc >> 3) - ((int32_t)s_bme.par_t1 << 1);
                    int32_t v2 = (v1 * (int32_t)s_bme.par_t2) >> 11;
                    int32_t v3 = ((((v1 >> 1) * (v1 >> 1)) >> 12) * ((int32_t)s_bme.par_t3 << 4)) >> 14;
                    s_bme.t_fine = v2 + v3;
                    g_diag.bme680_temp_x100 = ((s_bme.t_fine * 5) + 128) >> 8;

                    int32_t p1 = (s_bme.t_fine >> 1) - 64000;
                    int32_t p2 = ((((p1 >> 2) * (p1 >> 2)) >> 11) * (int32_t)s_bme.par_p6) >> 2;
                    p2 += ((p1 * (int32_t)s_bme.par_p5) << 1);
                    p2 = (p2 >> 2) + ((int32_t)s_bme.par_p4 << 16);
                    p1 = (((((p1 >> 2) * (p1 >> 2)) >> 13) * ((int32_t)s_bme.par_p3 << 5)) >> 3) +
                         (((int32_t)s_bme.par_p2 * p1) >> 1);
                    p1 = ((32768 + (p1 >> 18)) * (int32_t)s_bme.par_p1) >> 15;
                    int32_t pc = (1048576 - (int32_t)press_adc - (p2 >> 12)) * 3125;
                    if (p1 != 0) {
                        pc = (pc >= (1 << 30)) ? ((pc / p1) << 1) : ((pc << 1) / p1);
                        p1 = ((int32_t)s_bme.par_p9 * (int32_t)(((pc >> 3) * (pc >> 3)) >> 13)) >> 12;
                        p2 = ((pc >> 2) * (int32_t)s_bme.par_p8) >> 13;
                        int32_t p3 = ((pc >> 8) * (pc >> 8) * (pc >> 8) * (int32_t)s_bme.par_p10) >> 17;
                        g_diag.bme680_press_pa = (uint32_t)(pc + ((p1 + p2 + p3 + ((int32_t)s_bme.par_p7 << 7)) >> 4));
                    }

                    int32_t ts = g_diag.bme680_temp_x100;
                    int32_t h1 = (int32_t)hum_adc - ((int32_t)s_bme.par_h1 << 4) - (((ts * (int32_t)s_bme.par_h3) / 100) >> 1);
                    int32_t h2 = ((int32_t)s_bme.par_h2 * (((ts * (int32_t)s_bme.par_h4) / 100) +
                                 (((ts * ((ts * (int32_t)s_bme.par_h5) / 100)) >> 6) / 100) + (1 << 14))) >> 10;
                    int32_t h3 = h1 * h2;
                    int32_t h4 = (((int32_t)s_bme.par_h6 << 7) + ((ts * (int32_t)s_bme.par_h7) / 100)) >> 4;
                    int32_t h6 = (h4 * (((h3 >> 14) * (h3 >> 14)) >> 10)) >> 1;
                    int32_t hc = (((h3 + h6) >> 10) * 1000) >> 12;
                    if (hc < 0) hc = 0;
                    if (hc > 100000) hc = 100000;
                    g_diag.bme680_hum_x100 = (uint32_t)(hc / 10);

                    if ((d[14] & 0x20U) && gas_adc > 0) {
                        uint32_t denom = ((uint32_t)gas_adc > 512U) ? (((uint32_t)gas_adc - 512U) * 3U + 256U) : 256U;
                        g_diag.bme680_gas_ohm = (2140000000U >> (gas_range + 4U)) / denom;
                    }

                    g_diag.online_mask |= SENS_BIT_BME680;
                    rtos_event_set(&g_sensor_events, SENS_BIT_BME680);
                }
            }
        }

        rtos_event_set(&g_hb_events, HB_BIT_BME680);
        rtos_delay_until(&last_wake, 3000U);   /* Bosch BME680: chế độ Low Power = 3 s/mẫu (1 Hz chỉ dùng ngắn hạn: ~12 mA, tự nóng) */
    }
}

/* =========================================================================
 * TASK 4: Task_BH1750 (Periodic 1000 ms)
 * ========================================================================= */
void Task_BH1750(void *arg) {
    (void)arg;
    uint8_t inited = 0;
    uint8_t probe_div = 0;
    uint32_t last_wake = rtos_now();

    while (1) {
        /* Hot-plug: nếu chưa thấy lúc boot thì mỗi 3 giây thử probe nhẹ 0x23 / 0x5C */
        if (!s_addr_bh1750 && (++probe_div >= 3U)) {
            probe_div = 0;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                if (i2c1_probe(0x23U))      s_addr_bh1750 = 0x23U;
                else if (i2c1_probe(0x5CU)) s_addr_bh1750 = 0x5CU;
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
        }

        if (s_addr_bh1750 && !inited) {
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                uint8_t pwr = 0x01U; /* Power ON */
                uint8_t cmd = 0x10U; /* Cont H-Res */
                (void)i2c1_write(s_addr_bh1750, &pwr, 1);
                if (i2c1_write(s_addr_bh1750, &cmd, 1) == 0) inited = 1;
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
            if (inited) rtos_delay(180);
        }

        if (inited) {
            uint8_t d[2];
            int rd = -1;
            if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                rd = i2c1_read(s_addr_bh1750, d, 2);
                rtos_mutex_unlock(&g_i2c1_mutex);
            }
            if (rd == 0) {
                uint32_t raw = ((uint32_t)d[0] << 8) | d[1];
                g_diag.bh1750_lux  = (raw * 10U) / 12U;
                g_diag.online_mask |= SENS_BIT_BH1750;
                rtos_event_set(&g_sensor_events, SENS_BIT_BH1750);
            } else {
                inited = 0;
                if (rtos_mutex_lock(&g_i2c1_mutex, 100)) {
                    i2c1_recover();
                    if (!i2c1_probe(s_addr_bh1750)) {
                        s_addr_bh1750 = 0;
                        g_diag.online_mask &= ~SENS_BIT_BH1750;
                    }
                    rtos_mutex_unlock(&g_i2c1_mutex);
                }
            }
        }

        rtos_event_set(&g_hb_events, HB_BIT_BH1750);
        rtos_delay_until(&last_wake, 1000U);
    }
}

/* =========================================================================
 * TASK 5: Task_ZH03B (Winsen ZH03B trên USART2 - Periodic 200 ms)
 * ========================================================================= */
void Task_ZH03B(void *arg) {
    (void)arg;
    static const uint8_t cmd_wake[9]   = {0xFF, 0x01, 0xA7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x58};
    static const uint8_t cmd_active[9] = {0xFF, 0x01, 0x78, 0x40, 0x00, 0x00, 0x00, 0x00, 0x47};
    usart2_send(cmd_wake, 9);
    rtos_delay(80);
    usart2_send(cmd_active, 9);

    uint8_t state = 0, idx = 0, total = 0, frame[32];
    uint32_t last_wake = rtos_now();

    while (1) {
        uint8_t b;
        while (usart2_read_byte(&b)) {
            switch (state) {
                case 0:
                    if (b == 0x42U) { frame[0] = b; state = 1; }
                    break;
                case 1:
                    if (b == 0x4DU) { frame[1] = b; idx = 2; state = 2; }
                    else if (b != 0x42U) state = 0;
                    break;
                case 2:
                    frame[idx++] = b;
                    if (idx == 4U) {
                        /* Do dai khung = 4 + truong LEN: ZH03B gui 24 byte (0x14) hoac 32 byte (0x1C) */
                        if (frame[2] == 0x00U && (frame[3] == 0x14U || frame[3] == 0x1CU)) {
                            total = (uint8_t)(4U + frame[3]);
                        } else {
                            state = 0;
                        }
                    } else if (idx > 4U && idx >= total) {
                        uint16_t sum = 0;
                        for (int i = 0; i < (int)total - 2; i++) sum += frame[i];
                        uint16_t ck = (uint16_t)(((uint16_t)frame[total - 2U] << 8) | frame[total - 1U]);
                        state = 0;
                        if (sum == ck) {
                            g_diag.zh03b_pm1   = ((uint32_t)frame[10] << 8) | frame[11];
                            g_diag.zh03b_pm25  = ((uint32_t)frame[12] << 8) | frame[13];
                            g_diag.zh03b_pm10  = ((uint32_t)frame[14] << 8) | frame[15];
                            g_diag.zh03b_pkt_ok++;
                            g_diag.online_mask |= SENS_BIT_ZH03B;
                            rtos_event_set(&g_sensor_events, SENS_BIT_ZH03B);
                        }
                    }
                    break;
            }
        }

        rtos_event_set(&g_hb_events, HB_BIT_ZH03B);
        rtos_delay_until(&last_wake, 200U);
    }
}

/* =========================================================================
 * TASK 6: Task_SenseAir (SenseAir S8 Modbus RTU trên USART1 - Periodic 2000 ms)
 * ========================================================================= */
void Task_SenseAir(void *arg) {
    (void)arg;
    static const uint8_t cmd_co2[8] = {0xFE, 0x04, 0x00, 0x03, 0x00, 0x01, 0xD5, 0xC5};
    uint32_t last_wake = rtos_now();

    while (1) {
        uint8_t dump;
        while (usart1_read_byte(&dump)); /* Xóa rác cũ */

        usart1_send(cmd_co2, 8);
        rtos_delay(80); /* Nhường CPU 80 ms chờ S8 phản hồi 7 byte @ 9600 bps */

        uint8_t resp[7], idx = 0, b;
        while (usart1_read_byte(&b)) {
            if (idx == 0 && b != 0xFEU) continue;
            if (idx == 1 && b != 0x04U) { idx = 0; continue; }
            if (idx == 2 && b != 0x02U) { idx = 0; continue; }
            resp[idx++] = b;
            if (idx >= 7U) {
                uint16_t calc = crc16_modbus(resp, 5);
                uint16_t recv = (uint16_t)resp[5] | ((uint16_t)resp[6] << 8);
                if (calc == recv) {
                    g_diag.s8_co2_ppm  = ((uint32_t)resp[3] << 8) | resp[4];
                    g_diag.s8_pkt_ok++;
                    g_diag.online_mask |= SENS_BIT_SENSEAIR;
                    rtos_event_set(&g_sensor_events, SENS_BIT_SENSEAIR);
                }
                break;
            }
        }

        rtos_event_set(&g_hb_events, HB_BIT_SENSEAIR);
        rtos_delay_until(&last_wake, 2000U);
    }
}
