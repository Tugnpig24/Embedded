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
static void draw_static_layout(void) {
    ili9341_fill_rect(0, 0, 320, 240, RGB565_DARKBG);

    /* Header bar */
    ili9341_fill_rect(0, 0, 320, 24, RGB565_NAVY);
    ili9341_draw_str(6, 5, "STM32 RTOS NODE-", RGB565_CYAN, RGB565_NAVY, 2);
    ili9341_draw_int(198, 5, (int32_t)g_diag.node_id, RGB565_YELLOW, RGB565_NAVY, 2);

    /* 6 Card khung (2 hàng x 3 cột, mỗi ô 102x90) */
    const char *titles[6] = {"SHT31 T/RH", "ZH03B PM2.5", "S8 CO2 PPM",
                             "SGP40 VOC",  "BME680 HPA",  "BH1750 LUX"};
    for (uint8_t i = 0; i < 6; i++) {
        uint16_t cx = (uint16_t)(4U + (i % 3U) * 105U);
        uint16_t cy = (uint16_t)(30U + (i / 3U) * 94U);
        ili9341_fill_rect(cx, cy, 102, 88, RGB565_CARD);
        ili9341_draw_str((uint16_t)(cx + 6U), (uint16_t)(cy + 6U),
                         titles[i], RGB565_CYAN, RGB565_CARD, 1);
    }

    /* Footer bar */
    ili9341_fill_rect(0, 222, 320, 18, RGB565_NAVY);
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

        /* Ô 1: SHT31 (Temp & RH) */
        if (p.online_mask & SENS_BIT_SHT31) {
            ili9341_draw_str(10, 46, "        ", RGB565_WHITE, RGB565_CARD, 2);
            ili9341_draw_fixed2(10, 46, p.sht31_temp_x100, RGB565_GREEN, RGB565_CARD, 2);
            ili9341_draw_str(10, 76, "RH:       ", RGB565_GRAY, RGB565_CARD, 1);
            ili9341_draw_fixed2(34, 76, (int32_t)p.sht31_rh_x100, RGB565_WHITE, RGB565_CARD, 1);
        } else {
            ili9341_draw_str(10, 52, "OFFLINE", RGB565_RED, RGB565_CARD, 1);
        }

        /* Ô 2: Winsen ZH03B (PM2.5 & PM10) */
        if (p.online_mask & SENS_BIT_ZH03B) {
            uint16_t col = (p.zh03b_pm25 > 50U) ? RGB565_RED : RGB565_GREEN;
            ili9341_draw_str(115, 46, "      ", col, RGB565_CARD, 2);
            ili9341_draw_int(115, 46, (int32_t)p.zh03b_pm25, col, RGB565_CARD, 2);
            ili9341_draw_str(115, 76, "PM10:     ", RGB565_GRAY, RGB565_CARD, 1);
            ili9341_draw_int(151, 76, (int32_t)p.zh03b_pm10, RGB565_WHITE, RGB565_CARD, 1);
        } else {
            ili9341_draw_str(115, 52, "OFFLINE", RGB565_RED, RGB565_CARD, 1);
        }

        /* Ô 3: SenseAir S8 (CO2 ppm) */
        if (p.online_mask & SENS_BIT_SENSEAIR) {
            uint16_t col = (p.s8_co2_ppm > 1000U) ? RGB565_RED : RGB565_GREEN;
            ili9341_draw_str(220, 46, "      ", col, RGB565_CARD, 2);
            ili9341_draw_int(220, 46, (int32_t)p.s8_co2_ppm, col, RGB565_CARD, 2);
            ili9341_draw_str(220, 76, "NDIR PPM", RGB565_GRAY, RGB565_CARD, 1);
        } else {
            ili9341_draw_str(220, 52, "OFFLINE", RGB565_RED, RGB565_CARD, 1);
        }

        /* Ô 4: SGP40 (VOC Raw) */
        if (p.online_mask & SENS_BIT_SGP40) {
            ili9341_draw_str(10, 140, "      ", RGB565_YELLOW, RGB565_CARD, 2);
            ili9341_draw_int(10, 140, (int32_t)p.sgp40_sraw, RGB565_YELLOW, RGB565_CARD, 2);
            ili9341_draw_str(10, 170, "RAW TICKS", RGB565_GRAY, RGB565_CARD, 1);
        } else {
            ili9341_draw_str(10, 146, "OFFLINE", RGB565_RED, RGB565_CARD, 1);
        }

        /* Ô 5: BME680 (Áp suất hPa & Gas) */
        if (p.online_mask & SENS_BIT_BME680) {
            ili9341_draw_str(115, 140, "      ", RGB565_GREEN, RGB565_CARD, 2);
            ili9341_draw_int(115, 140, (int32_t)(p.bme680_press_pa / 100U), RGB565_GREEN, RGB565_CARD, 2);
            ili9341_draw_str(115, 170, "G:        ", RGB565_GRAY, RGB565_CARD, 1);
            ili9341_draw_int(129, 170, (int32_t)(p.bme680_gas_ohm / 1000U), RGB565_WHITE, RGB565_CARD, 1);
        } else {
            ili9341_draw_str(115, 146, "OFFLINE", RGB565_RED, RGB565_CARD, 1);
        }

        /* Ô 6: BH1750 (Lux) */
        if (p.online_mask & SENS_BIT_BH1750) {
            ili9341_draw_str(220, 140, "      ", RGB565_YELLOW, RGB565_CARD, 2);
            ili9341_draw_int(220, 140, (int32_t)p.bh1750_lux, RGB565_YELLOW, RGB565_CARD, 2);
            ili9341_draw_str(220, 170, "LIGHT LX", RGB565_GRAY, RGB565_CARD, 1);
        } else {
            ili9341_draw_str(220, 146, "OFFLINE", RGB565_RED, RGB565_CARD, 1);
        }

        /* Footer: Uptime giây + Số gói đóng + PING + Trạng thái */
        ili9341_draw_str(6, 227, "UP:     S PKT:     PING:    ", RGB565_WHITE, RGB565_NAVY, 1);
        ili9341_draw_int(24, 227, (int32_t)(rtos_now() / 1000U), RGB565_YELLOW, RGB565_NAVY, 1);
        ili9341_draw_int(90, 227, (int32_t)g_diag.packed_count, RGB565_CYAN, RGB565_NAVY, 1);
        ili9341_draw_int(150, 227, (int32_t)g_diag.gw_ping_tx, RGB565_CYAN, RGB565_NAVY, 1);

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
