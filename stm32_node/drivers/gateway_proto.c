#include "stm32f103_regs.h"
#include "app_shared.h"

/* =========================================================================
 * TASK 7: Task_Packager (Task Đóng gói)
 * Chờ Cờ RTOS g_sensor_events, đóng gói snapshot -> ném vào Queue_ToMonitor & Queue_ToGateway
 * ========================================================================= */
void Task_Packager(void *arg) {
    (void)arg;
    uint8_t seq = 0;
    uint32_t last_gw_push_ms = 0;

    while (1) {
        /* Chờ bất kỳ cờ cảm biến mới nào (hoặc timeout 1000 ms) */
        (void)rtos_event_wait(&g_sensor_events, SENS_ALL_MASK, 0, 1, 1000U);

        uint32_t now = rtos_now();
        SensorPacket_t pkt;
        pkt.timestamp_ms     = now;
        pkt.node_id          = (uint8_t)g_diag.node_id;
        pkt.seq              = seq++;
        pkt.online_mask      = (uint8_t)g_diag.online_mask;
        pkt.alarm_mask       = (uint8_t)g_diag.alarm_mask;
        pkt.sht31_temp_x100  = (int16_t)g_diag.sht31_temp_x100;
        pkt.sht31_rh_x100    = (uint16_t)g_diag.sht31_rh_x100;
        pkt.sgp40_sraw       = (uint16_t)g_diag.sgp40_sraw;
        pkt.bme680_temp_x100 = (int16_t)g_diag.bme680_temp_x100;
        pkt.bme680_press_pa  = g_diag.bme680_press_pa;
        pkt.bme680_hum_x100  = (uint16_t)g_diag.bme680_hum_x100;
        pkt.bme680_gas_ohm   = g_diag.bme680_gas_ohm;
        pkt.bh1750_lux       = (uint16_t)g_diag.bh1750_lux;
        pkt.zh03b_pm1        = (uint16_t)g_diag.zh03b_pm1;
        pkt.zh03b_pm25       = (uint16_t)g_diag.zh03b_pm25;
        pkt.zh03b_pm10       = (uint16_t)g_diag.zh03b_pm10;
        pkt.s8_co2_ppm       = (uint16_t)g_diag.s8_co2_ppm;

        g_latest_pkt = pkt;
        g_diag.packed_count++;

        /* 1. Ném tới Task Giám sát qua Queue_ToMonitor */
        (void)rtos_queue_send(&g_q_monitor, &pkt, 0);

        /* 2. Ném tới Task Truyền thông Gateway mỗi 4000 ms qua Queue_ToGateway */
        if ((now - last_gw_push_ms) >= 4000U) {
            last_gw_push_ms = now;
            (void)rtos_queue_send(&g_q_gateway, &pkt, 0);
        }

        /* 3. Phất Cờ RTOS báo Task_LCD cập nhật giao diện */
        rtos_event_set(&g_sys_events, SYS_EVT_LCD_REFRESH);
        rtos_event_set(&g_hb_events, HB_BIT_PACKAGER);

        /* Chống dồn gói quá nhanh nếu nhiều cảm biến set cờ liên tiếp */
        rtos_delay(500U);
    }
}

/* =========================================================================
 * TASK 8: Task_Monitor (Task Giám sát ngưỡng, Heartbeat Watchdog & Power Saving)
 * ========================================================================= */
void Task_Monitor(void *arg) {
    (void)arg;
    uint32_t last_active_ms = rtos_now();
    uint32_t last_wdg_ms    = rtos_now();

    while (1) {
        SensorPacket_t pkt;
        /* Chờ gói từ Task Đóng gói ném sang (timeout 500 ms) */
        if (rtos_queue_recv(&g_q_monitor, &pkt, 500U)) {
            uint32_t alarms = 0;
            if ((pkt.online_mask & SENS_BIT_ZH03B)    && pkt.zh03b_pm25 > 50U)      alarms |= ALARM_HIGH_PM25;
            if ((pkt.online_mask & SENS_BIT_SENSEAIR) && pkt.s8_co2_ppm > 1000U)    alarms |= ALARM_HIGH_CO2;
            if ((pkt.online_mask & SENS_BIT_SHT31)    && pkt.sht31_temp_x100 > 3800) alarms |= ALARM_HIGH_TEMP;
            /* SGP40 cần < 60 s để ổn định sau khi bật nguồn (datasheet): không báo VOC trong 60 s đầu */
            if ((pkt.online_mask & SENS_BIT_SGP40)    && g_voc_level >= 2U && rtos_now() >= 60000U) alarms |= ALARM_HIGH_VOC;

            g_diag.alarm_mask = alarms;
            if (alarms) {
                rtos_event_set(&g_sys_events, SYS_EVT_ALARM);
                last_active_ms = rtos_now(); /* Có cảnh báo -> tự bật sáng màn hình! */
            } else {
                rtos_event_clear(&g_sys_events, SYS_EVT_ALARM);
            }
        }

        uint32_t now = rtos_now();

        /* Xử lý nút nhấn đánh thức PA0 (EXTI0) & Power Saving đèn nền LCD (PB8) */
        if (rtos_event_get(&g_sys_events) & SYS_EVT_USER_WAKE) {
            /* Nút PA0: nếu màn đang tắt tiết kiệm điện thì chỉ đánh thức; nếu đang sáng thì xoay vòng mức sáng PWM */
            uint8_t was_sleeping = (rtos_event_get(&g_sys_events) & SYS_EVT_POWER_SAVE) ? 1U : 0U;
            rtos_event_clear(&g_sys_events, SYS_EVT_USER_WAKE | SYS_EVT_POWER_SAVE);
            last_active_ms = now;
            if (!was_sleeping) {
                static const uint8_t k_bl_levels[4] = { 100U, 60U, 30U, 15U };   /* % độ sáng */
                static uint8_t s_bl_idx = 0U;
                s_bl_idx = (uint8_t)((s_bl_idx + 1U) & 3U);
                board_lcd_set_brightness(k_bl_levels[s_bl_idx]);
            }
            board_lcd_backlight(1);
        } else if (!SCREEN_ALWAYS_ON && (now - last_active_ms) >= 60000U) {
            /* Sau 60s không nhấn nút & không có cảnh báo -> tắt đèn nền LCD (~60mA tiết kiệm!) */
            rtos_event_set(&g_sys_events, SYS_EVT_POWER_SAVE);
            board_lcd_backlight(0);
        } else {
            rtos_event_clear(&g_sys_events, SYS_EVT_POWER_SAVE);
            board_lcd_backlight(1);
        }

        /* Kiểm tra Cờ Heartbeat của toàn bộ hệ thống mỗi 2000 ms trước khi kick IWDG */
        if ((now - last_wdg_ms) >= 2000U) {
            last_wdg_ms = now;
            uint32_t hb = rtos_event_get(&g_hb_events);
            if ((hb & HB_CORE_MASK) == HB_CORE_MASK) {
                rtos_event_clear(&g_hb_events, 0x1FFU);
                iwdg_kick();
                g_diag.iwdg_kicks++;
            }
        }

        /* Cập nhật bảng chẩn đoán Kernel cho ST-Link đọc */
        g_diag.uptime_ms      = now;
        g_diag.ctx_switches   = g_rtos_stats.ctx_switches;
        g_diag.idle_wfi_count = g_rtos_stats.idle_wfi_count;
        g_diag.sys_flags      = rtos_event_get(&g_sys_events);
        for (uint32_t i = 0; i < 11U && i < g_rtos_stats.num_tasks; i++) {
            g_diag.task_runs[i] = g_tcbs[i].run_count;
        }

        board_led_toggle();

        /* LED canh bao ngoai (PB9): co canh bao -> nhap nhay theo chu ky vong lap (~500 ms), khong -> tat */
        if (g_diag.alarm_mask) {
            static uint8_t s_alarm_phase = 0U;
            s_alarm_phase ^= 1U;
            board_alarm_led(s_alarm_phase);
        } else {
            board_alarm_led(0);
        }
    }
}

/* =========================================================================
 * TASK 9: Task_Gateway (Truyền thông USART3 lên ESP32 DevKit V1 + PING/PONG)
 * Frame: [0xAA 0x55] [NODE_ID] [TYPE] [SEQ] [LEN] [PAYLOAD...] [CRC16_L CRC16_H]
 * ========================================================================= */
volatile uint32_t g_time_sod   = 0xFFFFFFFFU;
volatile uint32_t g_time_at_ms  = 0;

static void gw_send_frame(uint8_t msg_type, uint8_t seq, const uint8_t *payload, uint8_t len) {
    uint8_t frame[48];
    if (len > 36U) len = 36U;

    frame[0] = PROTO_SOF1;
    frame[1] = PROTO_SOF2;
    frame[2] = (uint8_t)g_diag.node_id;
    frame[3] = msg_type;
    frame[4] = seq;
    frame[5] = len;

    for (uint8_t i = 0; i < len; i++) frame[6U + i] = payload[i];

    uint16_t crc = crc16_modbus(frame, (uint16_t)(6U + len));
    frame[6U + len] = (uint8_t)(crc & 0xFFU);
    frame[7U + len] = (uint8_t)(crc >> 8);

    usart3_send(frame, (uint16_t)(8U + len));
}

static void put_u16_le(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put_u32_le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

void Task_Gateway(void *arg) {
    (void)arg;
    uint8_t  ping_seq      = 0;
    uint32_t last_ping_ms  = 0;
    uint32_t last_pong_ms  = 0;
    uint32_t ping_sent_at  = 0;

    /* Parser FSM cho gói nhận về từ ESP32 Gateway (PONG / ACK / PING từ Gateway) */
    uint8_t rx_state = 0, rx_idx = 0, rx_len = 0, rx_frame[48];

    while (1) {
        /* 1. Nếu có gói cảm biến mới trong Queue_ToGateway -> Đóng frame 30B payload bắn lên ESP32 */
        SensorPacket_t pkt;
        if (rtos_queue_recv(&g_q_gateway, &pkt, 100U)) {
            uint8_t pl[30];
            pl[0] = pkt.online_mask;
            pl[1] = pkt.alarm_mask;
            put_u16_le(&pl[2],  (uint16_t)pkt.sht31_temp_x100);
            put_u16_le(&pl[4],  pkt.sht31_rh_x100);
            put_u16_le(&pl[6],  pkt.sgp40_sraw);
            put_u16_le(&pl[8],  (uint16_t)pkt.bme680_temp_x100);
            put_u32_le(&pl[10], pkt.bme680_press_pa);
            put_u16_le(&pl[14], pkt.bme680_hum_x100);
            put_u32_le(&pl[16], pkt.bme680_gas_ohm);
            put_u16_le(&pl[20], pkt.bh1750_lux);
            put_u16_le(&pl[22], pkt.zh03b_pm1);
            put_u16_le(&pl[24], pkt.zh03b_pm25);
            put_u16_le(&pl[26], pkt.zh03b_pm10);
            put_u16_le(&pl[28], pkt.s8_co2_ppm);

            gw_send_frame(MSG_TYPE_DATA, pkt.seq, pl, 30U);
            g_diag.gw_data_tx++;
        }

        uint32_t now = rtos_now();

        /* 2. Định kỳ mỗi 3000 ms bắn gói PING sang ESP32 Gateway */
        if ((now - last_ping_ms) >= 3000U) {
            last_ping_ms = now;
            ping_sent_at = now;
            uint8_t ping_pl[4];
            put_u32_le(ping_pl, now);
            gw_send_frame(MSG_TYPE_PING, ping_seq++, ping_pl, 4U);
            g_diag.gw_ping_tx++;

            if ((now - last_pong_ms) > 9000U) {
                g_diag.gw_online = 0;
            }
        }

        /* 3. Lắng nghe phản hồi PONG / ACK từ ESP32 trên USART3 */
        uint8_t b;
        while (usart3_read_byte(&b)) {
            switch (rx_state) {
                case 0:
                    if (b == PROTO_SOF1) { rx_frame[0] = b; rx_state = 1; }
                    break;
                case 1:
                    if (b == PROTO_SOF2) { rx_frame[1] = b; rx_idx = 2; rx_state = 2; }
                    else rx_state = (b == PROTO_SOF1) ? 1 : 0;
                    break;
                case 2:
                    rx_frame[rx_idx++] = b;
                    if (rx_idx == 6U) {
                        rx_len = rx_frame[5];
                        if (rx_len > 36U) rx_state = 0;
                    } else if (rx_idx >= (uint8_t)(8U + rx_len)) {
                        uint16_t calc = crc16_modbus(rx_frame, (uint16_t)(6U + rx_len));
                        uint16_t recv = (uint16_t)rx_frame[6U + rx_len] |
                                        ((uint16_t)rx_frame[7U + rx_len] << 8);
                        rx_state = 0;
                        if (calc == recv && (rx_frame[2] == g_diag.node_id || rx_frame[2] == 0xFFU)) {
                            uint8_t type = rx_frame[3];
                            if ((type == MSG_TYPE_PONG || type == MSG_TYPE_ACK) && rx_len >= 4U) {
                                /* ESP32 gui kem gio NTP: 4 byte LE = so giay trong ngay */
                                uint32_t sod = (uint32_t)rx_frame[6] | ((uint32_t)rx_frame[7] << 8) |
                                               ((uint32_t)rx_frame[8] << 16) | ((uint32_t)rx_frame[9] << 24);
                                if (sod < 86400U) { g_time_at_ms = rtos_now(); g_time_sod = sod; }
                            }
                            if (type == MSG_TYPE_PONG) {
                                g_diag.gw_pong_rx++;
                                g_diag.gw_last_rtt_ms = rtos_now() - ping_sent_at;
                                g_diag.gw_online      = 1;
                                last_pong_ms          = rtos_now();
                            } else if (type == MSG_TYPE_ACK) {
                                g_diag.gw_ack_rx++;
                                g_diag.gw_online = 1;
                                last_pong_ms     = rtos_now();
                            } else if (type == MSG_TYPE_PING) {
                                /* Nếu ESP32 chủ động PING xuống Node -> trả PONG ngay! */
                                gw_send_frame(MSG_TYPE_PONG, rx_frame[4], 0, 0);
                            }
                        }
                    }
                    break;
            }
        }

        rtos_event_set(&g_hb_events, HB_BIT_GATEWAY);
    }
}
