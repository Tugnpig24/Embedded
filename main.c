#include "stm32f103_regs.h"
#include "rtos.h"
#include "app_shared.h"
#include "ili9341.h"

/* ====== Đối tượng RTOS toàn cục ====== */
volatile RtosDiag_t g_diag;
SensorPacket_t      g_latest_pkt;

rtos_mutex_t g_i2c1_mutex;
rtos_event_t g_sensor_events;
rtos_event_t g_hb_events;
rtos_event_t g_sys_events;
rtos_queue_t g_q_monitor;
rtos_queue_t g_q_gateway;

static SensorPacket_t s_q_mon_buf[4];
static SensorPacket_t s_q_gw_buf[4];

/* ====== Stack riêng cho 10 Task ứng dụng (+ Idle Task trong Kernel = 11 Task) ====== */
static uint32_t stk_sht31[128];     /* 512 B */
static uint32_t stk_sgp40[128];     /* 512 B */
static uint32_t stk_bme680[160];    /* 640 B */
static uint32_t stk_bh1750[128];    /* 512 B */
static uint32_t stk_zh03b[128];     /* 512 B */
static uint32_t stk_senseair[128];  /* 512 B */
static uint32_t stk_packager[160];  /* 640 B */
static uint32_t stk_monitor[160];   /* 640 B */
static uint32_t stk_gateway[192];   /* 768 B */
static uint32_t stk_lcd[256];       /* 1024 B (buffer ký tự DMA) */

/* =========================================================================
 * TASK 10: Task_LCD (2.4" TFT SPI 240x320 v1.3 - Landscape 320x240 Dashboard)
 * Vẽ 6 thẻ cảm biến + Header Node/Gateway Ping + Thanh trạng thái RTOS
 * ========================================================================= */
/* ====== Luoi 6 the dong nhat: tieu de / gia tri 1 / nhan 1 / gia tri 2 / nhan 2 ====== */
#define CARD_X(i)  ((uint16_t)(4U + ((i) % 3U) * 105U))
#define CARD_Y(i)  ((uint16_t)(30U + ((i) / 3U) * 94U))
#define VAL_X(i)   ((uint16_t)(CARD_X(i) + 8U))
#define V1_Y(i)    ((uint16_t)(CARD_Y(i) + 20U))
#define U1_Y(i)    ((uint16_t)(CARD_Y(i) + 39U))
#define V2_Y(i)    ((uint16_t)(CARD_Y(i) + 54U))
#define U2_Y(i)    ((uint16_t)(CARD_Y(i) + 73U))
#define VAL_W      7U   /* so ky tu toi da moi gia tri (cap 2 = 12 px/ky tu) */

static void draw_static_layout(void) {
    ili9341_fill_rect(0, 0, 320, 240, RGB565_DARKBG);

    /* Header bar */
    ili9341_fill_rect(0, 0, 320, 24, RGB565_NAVY);
    ili9341_draw_str(6, 5, "STM32 RTOS NODE-", RGB565_CYAN, RGB565_NAVY, 2);
    ili9341_draw_int(198, 5, (int32_t)g_diag.node_id, RGB565_YELLOW, RGB565_NAVY, 2);

    const char *titles[6] = {"SHT31",     "ZH03B",      "SENSEAIR S8",
                             "SGP40",     "BME680",     "BH1750"};
    const char *unit1[6]  = {"TEMP C",    "PM2.5 UG/M3", "CO2 PPM",
                             "VOC RAW",   "PRESS HPA",   "LIGHT LUX"};
    const char *unit2[6]  = {"HUMIDITY %", "PM10 UG/M3", "CO2 LEVEL",
                             "VOC LEVEL", "GAS KOHM",    "LIGHT LEVEL"};
    for (uint8_t i = 0; i < 6; i++) {
        ili9341_fill_rect(CARD_X(i), CARD_Y(i), 102, 88, RGB565_CARD);
        ili9341_draw_str((uint16_t)(CARD_X(i) + 6U), (uint16_t)(CARD_Y(i) + 6U),
                         titles[i], RGB565_CYAN, RGB565_CARD, 1);
        ili9341_draw_str(VAL_X(i), U1_Y(i), unit1[i], RGB565_GRAY, RGB565_CARD, 1);
        ili9341_draw_str(VAL_X(i), U2_Y(i), unit2[i], RGB565_GRAY, RGB565_CARD, 1);
    }

    /* Footer bar */
    ili9341_fill_rect(0, 222, 320, 18, RGB565_NAVY);
    ili9341_draw_str(6, 227, "UP:     S PKT:     PING:    ", RGB565_WHITE, RGB565_NAVY, 1);
}

static void card_offline(uint8_t i) {
    ili9341_draw_str(VAL_X(i), V1_Y(i), "OFFLINE", RGB565_RED, RGB565_CARD, 2);
    ili9341_draw_str(VAL_X(i), V2_Y(i), "       ", RGB565_WHITE, RGB565_CARD, 2);
}

/* Chan doan tam thoi cho o BME680 khi OFFLINE: chip id doc duoc + danh sach dia chi I2C quet luc boot */
static void hex2(char *o, uint8_t v) {
    const char *h = "0123456789ABCDEF";
    o[0] = h[v >> 4]; o[1] = h[v & 15U];
}
static void bme_diag(void) {
    char l1[12] = "ID:       ";
    char l2[16] = "SCAN:           ";
    hex2(&l1[3], (uint8_t)g_diag.bme680_chip_id);
    l1[5] = ' ';
    const uint8_t *ad = (const uint8_t *)g_diag.i2c_found_addrs;
    uint32_t n = g_diag.i2c_found_count; if (n > 4U) n = 4U;
    l2[5] = (char)('0' + n); l2[6] = ' ';
    for (uint32_t k = 0; k < 3U && k < n; k++) { hex2(&l2[7U + k * 3U], ad[k]); }
    l1[11] = 0; l2[15] = 0;
    ili9341_draw_str(VAL_X(4), (uint16_t)(V2_Y(4) - 2U), l1, RGB565_YELLOW, RGB565_CARD, 1);
    ili9341_draw_str(VAL_X(4), (uint16_t)(V2_Y(4) + 7U), l2, RGB565_YELLOW, RGB565_CARD, 1);
}

static void card_status(uint8_t i, const char *txt7, uint16_t col) {
    ili9341_draw_str(VAL_X(i), V2_Y(i), txt7, col, RGB565_CARD, 2);
}

void Task_LCD(void *arg) {
    (void)arg;
    ili9341_init();
    draw_static_layout();

    while (1) {
        /* Chờ cờ SYS_EVT_LCD_REFRESH từ Task_Packager (hoặc tự refresh mỗi 1000 ms) */
        (void)rtos_event_wait(&g_sys_events, SYS_EVT_LCD_REFRESH, 0, 1, 1000U);

        /* Nếu đang ở chế độ tắt đèn nền tiết kiệm điện -> bỏ qua vẽ SPI để tiết kiệm CPU! */
        if (rtos_event_get(&g_sys_events) & SYS_EVT_POWER_SAVE) {
            rtos_event_set(&g_hb_events, HB_BIT_LCD);
            continue;
        }

        SensorPacket_t p = g_latest_pkt;

        /* Trạng thái Gateway góc phải Header */
        if (g_diag.gw_online) {
            ili9341_draw_str(242, 8, "GW:OK  ", RGB565_GREEN, RGB565_NAVY, 1);
        } else {
            ili9341_draw_str(242, 8, "GW:WAIT", RGB565_YELLOW, RGB565_NAVY, 1);
        }

        /* Ô 0: SHT31 (Nhiet do & Do am) */
        if (p.online_mask & SENS_BIT_SHT31) {
            uint16_t col = (p.sht31_temp_x100 > 3800) ? RGB565_RED : RGB565_GREEN;
            ili9341_draw_fixed2_w(VAL_X(0), V1_Y(0), p.sht31_temp_x100, VAL_W, col, RGB565_CARD, 2);
            ili9341_draw_fixed2_w(VAL_X(0), V2_Y(0), (int32_t)p.sht31_rh_x100, VAL_W, RGB565_WHITE, RGB565_CARD, 2);
        } else card_offline(0);

        /* Ô 1: ZH03B (PM2.5 & PM10) */
        if (p.online_mask & SENS_BIT_ZH03B) {
            uint16_t col = (p.zh03b_pm25 > 50U) ? RGB565_RED : RGB565_GREEN;
            ili9341_draw_int_w(VAL_X(1), V1_Y(1), (int32_t)p.zh03b_pm25, VAL_W, col, RGB565_CARD, 2);
            ili9341_draw_int_w(VAL_X(1), V2_Y(1), (int32_t)p.zh03b_pm10, VAL_W, RGB565_WHITE, RGB565_CARD, 2);
        } else card_offline(1);

        /* Ô 2: SenseAir S8 (CO2 ppm + muc danh gia) */
        if (p.online_mask & SENS_BIT_SENSEAIR) {
            uint16_t col = (p.s8_co2_ppm > 1000U) ? RGB565_RED : RGB565_GREEN;
            ili9341_draw_int_w(VAL_X(2), V1_Y(2), (int32_t)p.s8_co2_ppm, VAL_W, col, RGB565_CARD, 2);
            if (p.s8_co2_ppm > 1000U)      card_status(2, "HIGH   ", RGB565_RED);
            else if (p.s8_co2_ppm > 800U)  card_status(2, "FAIR   ", RGB565_YELLOW);
            else                           card_status(2, "GOOD   ", RGB565_GREEN);
        } else card_offline(2);

        /* Ô 3: SGP40 (VOC raw + muc danh gia) */
        if (p.online_mask & SENS_BIT_SGP40) {
            uint8_t lv = g_voc_level;
            uint16_t col = (lv >= 2U) ? RGB565_RED : (lv == 1U) ? RGB565_YELLOW : RGB565_GREEN;
            ili9341_draw_int_w(VAL_X(3), V1_Y(3), (int32_t)p.sgp40_sraw, VAL_W, col, RGB565_CARD, 2);
            if (lv >= 2U)      card_status(3, "HIGH   ", RGB565_RED);
            else if (lv == 1U) card_status(3, "FAIR   ", RGB565_YELLOW);
            else               card_status(3, "GOOD   ", RGB565_GREEN);
        } else card_offline(3);

        /* Ô 4: BME680 (Ap suat hPa & Gas kOhm) */
        if (p.online_mask & SENS_BIT_BME680) {
            ili9341_draw_int_w(VAL_X(4), V1_Y(4), (int32_t)(p.bme680_press_pa / 100U), VAL_W, RGB565_GREEN, RGB565_CARD, 2);
            ili9341_draw_int_w(VAL_X(4), V2_Y(4), (int32_t)(p.bme680_gas_ohm / 1000U), VAL_W, RGB565_WHITE, RGB565_CARD, 2);
        } else { card_offline(4); bme_diag(); }

        /* Ô 5: BH1750 (Lux + muc danh gia) */
        if (p.online_mask & SENS_BIT_BH1750) {
            ili9341_draw_int_w(VAL_X(5), V1_Y(5), (int32_t)p.bh1750_lux, VAL_W, RGB565_GREEN, RGB565_CARD, 2);
            if (p.bh1750_lux < 50U)        card_status(5, "DARK   ", RGB565_GRAY);
            else if (p.bh1750_lux < 1000U) card_status(5, "INDOOR ", RGB565_WHITE);
            else                           card_status(5, "BRIGHT ", RGB565_YELLOW);
        } else card_offline(5);

        /* Footer: Uptime giây + Số gói đóng + PING + Trạng thái */
        ili9341_draw_int_w(24, 227, (int32_t)(rtos_now() / 1000U), 5, RGB565_YELLOW, RGB565_NAVY, 1);
        ili9341_draw_int_w(90, 227, (int32_t)g_diag.packed_count, 5, RGB565_CYAN, RGB565_NAVY, 1);
        ili9341_draw_int_w(150, 227, (int32_t)g_diag.gw_ping_tx, 4, RGB565_CYAN, RGB565_NAVY, 1);

        if (p.alarm_mask) {
            ili9341_draw_str(236, 227, "ALARM! ", RGB565_RED, RGB565_NAVY, 1);
        } else {
            ili9341_draw_str(236, 227, "NORMAL ", RGB565_GREEN, RGB565_NAVY, 1);
        }

        rtos_event_set(&g_hb_events, HB_BIT_LCD);
    }
}

int main(void) {
    /* 1. Khởi tạo tầng thanh ghi MCAL */
    board_io_init();
    g_diag.node_id = board_get_node_id();

    usart1_init_9600();     /* PA9/PA10: SenseAir S8 */
    usart2_init_9600();     /* PA2/PA3:  Winsen ZH03B */
    usart3_init_115200();   /* PB10/PB11 (+ PB1 DE): ESP32 Gateway */
    i2c1_init_100khz();     /* PB6/PB7:  SHT31, SGP40, BME680, BH1750 */
    spi1_dma_init();        /* PA4/5/7 + PB12/13 + DMA1_Ch3: 2.4" TFT 240x320 */

    for (volatile uint32_t d = 0; d < 150000U; d++); /* Đợi 100ms ổn định nguồn cảm biến I2C */
    i2c1_recover();
    sensors_bus_scan_init();

    /* 2. Khởi tạo RTOS Kernel & Các đối tượng đồng bộ (Mutex, Cờ RTOS, Queue) */
    rtos_init();            /* Tự tạo Task 0: Idle_PwrSave (Prio 0, __WFI) */
    rtos_mutex_init(&g_i2c1_mutex);
    rtos_event_init(&g_sensor_events);
    rtos_event_init(&g_hb_events);
    rtos_event_init(&g_sys_events);
    rtos_queue_init(&g_q_monitor, s_q_mon_buf, sizeof(SensorPacket_t), 4U);
    rtos_queue_init(&g_q_gateway, s_q_gw_buf,  sizeof(SensorPacket_t), 4U);

    /* 3. Tạo 10 Task ứng dụng (tổng cộng 11 Thread chạy Preemptive Priority) */
    rtos_task_create("T1_SHT31",    Task_SHT31,    0, 3, stk_sht31,    128);
    rtos_task_create("T2_SGP40",    Task_SGP40,    0, 3, stk_sgp40,    128);
    rtos_task_create("T3_BME680",   Task_BME680,   0, 3, stk_bme680,   160);
    rtos_task_create("T4_BH1750",   Task_BH1750,   0, 3, stk_bh1750,   128);
    rtos_task_create("T5_ZH03B",    Task_ZH03B,    0, 4, stk_zh03b,    128);
    rtos_task_create("T6_SenseAir", Task_SenseAir, 0, 4, stk_senseair, 128);
    rtos_task_create("T7_Packager", Task_Packager, 0, 3, stk_packager, 160);
    rtos_task_create("T8_Monitor",  Task_Monitor,  0, 5, stk_monitor,  160);
    rtos_task_create("T9_Gateway",  Task_Gateway,  0, 5, stk_gateway,  192);
    rtos_task_create("T10_LCD_TFT", Task_LCD,      0, 2, stk_lcd,      256);

    /* 4. Bật phần cứng Independent Watchdog (6s) & Bắt đầu lập lịch RTOS! */
    iwdg_init_6s();
    rtos_start();

    while (1);
}
