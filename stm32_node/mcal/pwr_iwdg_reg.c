#include "stm32f103_regs.h"
#include "rtos.h"

extern rtos_event_t g_sys_events;
#define SYS_EVT_USER_WAKE   (1U << 0)

/* ---- PWM đèn nền bằng TIM4 + ngắt, đầu ra là PB8 dạng GPIO thường ----
 * Thử xuất xung trực tiếp từ TIM4_CH3 (AF push-pull) thì đèn nền KHÔNG sáng trên board này, trong khi
 * GPIO thường sáng, nên dùng cách tương đương: timer đặt chu kỳ + so sánh đặt độ rộng, ngắt đảo chân.
 * Chu kỳ PWM theo slide Actuators (Bright LED, p.211): "period must be short enough (< 1 ms)".
 * Timer clock = HSI 8 MHz, PSC = 0:
 *   f_pwm = 8 MHz / (ARR+1) = 8 MHz / 4000 = 2 kHz (chu kỳ 0,5 ms < 1 ms), độ phân giải 4000 bước.
 * Hai sự kiện (slide p.143: một timer đặt chu kỳ, một so sánh đặt độ rộng xung):
 *   - Update (CNT tràn về 0): kéo PB8 lên cao (nếu độ rộng > 0)
 *   - Compare CCR3 (CNT == CCR3): kéo PB8 xuống thấp
 * CCR3 > ARR -> không có sự kiện compare -> luôn sáng 100%; CCR3 = 0 -> luôn tắt.
 * Mặc định PB8 đã ở mức cao trước khi timer chạy, nên nếu ngắt không chạy thì đèn vẫn sáng đầy. */
#define BL_PWM_ARR          3999U
#define BL_DEFAULT_PCT      100U
#define TIM_SR_UIF          (1U << 0)
#define TIM_SR_CC3IF        (1U << 3)

static volatile uint8_t  s_bl_pct = (uint8_t)BL_DEFAULT_PCT;
static volatile uint32_t s_bl_ccr = BL_PWM_ARR + 1U;

void TIM4_IRQHandler(void) {
    uint32_t sr = TIM4_SR;
    TIM4_SR = ~(sr & (TIM_SR_UIF | TIM_SR_CC3IF));   /* xoá cờ đã xử lý (ghi 0 vào bit cần xoá) */
    if (sr & TIM_SR_CC3IF) GPIOB_BSRR = (1U << (8 + 16));        /* hết độ rộng xung: PB8 xuống thấp */
    if (sr & TIM_SR_UIF) {
        if (s_bl_ccr) GPIOB_BSRR = (1U << 8);                    /* đầu chu kỳ: PB8 lên cao */
        else          GPIOB_BSRR = (1U << (8 + 16));
    }
}

void board_lcd_set_brightness(uint8_t percent);

static void backlight_pwm_init(void) {
    RCC_APB1ENR |= (1U << 2);               /* TIM4EN */
    TIM4_PSC  = 0U;
    TIM4_ARR  = BL_PWM_ARR;
    board_lcd_set_brightness(s_bl_pct);
    TIM4_EGR |= 1U;                         /* UG: nạp lại bộ đếm */
    TIM4_SR   = 0U;
    TIM4_DIER = (1U << 0) | (1U << 3);      /* UIE | CC3IE */
    NVIC_ISER0 |= (1U << 30);               /* TIM4_IRQn = IRQ 30 */
    TIM4_CR1 |= 1U;                         /* CEN */
}

/* percent 0..100 -> độ rộng xung tuyến tính. Không dùng đường cong bình phương: mức thấp quá (vd 10% -> 1% duty
 * = xung 5 us) thì độ trễ ngắt vài us đã làm độ sáng dao động, mắt thấy nhấp nháy. Mức thấp nhất nên >= ~15%. */
void board_lcd_set_brightness(uint8_t percent) {
    if (percent > 100U) percent = 100U;
    s_bl_pct = percent;
    s_bl_ccr = ((uint32_t)percent * (BL_PWM_ARR + 1U)) / 100U;
    TIM4_CCR3 = s_bl_ccr;
}

void board_io_init(void) {
    RCC_APB2ENR |= (1U << 0) | (1U << 2) | (1U << 3) | (1U << 4); /* AFIO | IOPA | IOPB | IOPC */

    /* PC13: LED Status (Active LOW) */
    GPIOC_CRH &= ~(0xFU << 20);
    GPIOC_CRH |=  (0x2U << 20);
    GPIOC_BSRR =  (1U << 13);

    /* PB9: LED canh bao ngoai (active HIGH), tat luc boot. Output push-pull 2 MHz */
    GPIOB_CRH &= ~(0xFU << 4);
    GPIOB_CRH |=  (0x2U << 4);
    GPIOB_BSRR =  (1U << (9 + 16));

    /* PB8: LCD Backlight LED (nối chân LED của 2.4" TFT v1.3 -> Q1 transistor có sẵn trên màn!)
     * Điều sáng bằng PWM (TIM4 + ngắt, xem trên). PB8 là GPIO Push-Pull thường, bật sáng trước khi timer chạy. */
    GPIOB_CRH &= ~(0xFU << 0);
    GPIOB_CRH |=  (0x2U << 0);  /* Output Push-Pull 2MHz */
    GPIOB_BSRR =  (1U << 8);    /* Sáng đầy lúc khởi động */
    backlight_pwm_init();

    /* PB15: Jumper chọn NODE_ID (Input Pull-Up: Nối GND = Node 1, Để hở = Node 2) */
    GPIOB_CRH &= ~(0xFU << 28);
    GPIOB_CRH |=  (0x8U << 28);
    GPIOB_ODR |=  (1U << 15);

    /* PA0: Nút nhấn Wakeup đánh thức màn hình (Input Pull-Up + EXTI0 Falling Edge) */
    GPIOA_CRL &= ~(0xFU << 0);
    GPIOA_CRL |=  (0x8U << 0);
    GPIOA_ODR |=  (1U << 0);

    AFIO_EXTICR1 &= ~0xFU;      /* EXTI0 -> PA0 */
    EXTI_FTSR    |= 1U;         /* Falling edge */
    EXTI_PR       = 1U;
    EXTI_IMR     |= 1U;
    NVIC_ISER0   |= (1U << 6);  /* EXTI0_IRQn = IRQ 6 */
}

uint8_t board_get_node_id(void) {
    /* PB15 kéo GND -> Node 1 (0x01), để hở Pull-Up -> Node 2 (0x02) */
    return (GPIOB_IDR & (1U << 15)) ? 0x02U : 0x01U;
}

void board_alarm_led(uint8_t state) {
    GPIOB_BSRR = state ? (1U << 9) : (1U << (9 + 16));
}

void board_led_toggle(void) {
    GPIOC_ODR ^= (1U << 13);
}

void board_lcd_backlight(uint8_t on) {
    /* on -> trở về mức sáng đã đặt (mặc định 100%); off -> PWM 0% (nhớ mức s_bl_pct để bật lại) */
    if (on) {
        uint8_t keep = s_bl_pct;
        board_lcd_set_brightness(keep ? keep : (uint8_t)BL_DEFAULT_PCT);
    } else {
        s_bl_ccr = 0U;
        TIM4_CCR3 = 0U;
        GPIOB_BSRR = (1U << (8 + 16));
    }
}

void EXTI0_IRQHandler(void) {
    if (EXTI_PR & 1U) {
        EXTI_PR = 1U;
        rtos_event_set(&g_sys_events, SYS_EVT_USER_WAKE);
    }
}

/* Independent Watchdog ~6 giây (dừng đếm khi ST-Link halt để đọc RAM an toàn) */
void iwdg_init_6s(void) {
    DBGMCU_CR |= (1U << 8);     /* DBG_IWDG_STOP khi debug qua ST-Link */
    IWDG_KR    = 0x5555U;       /* Mở khóa PR & RLR */
    IWDG_PR    = 4U;            /* Prescaler /64 -> ~625 Hz */
    IWDG_RLR   = 3750U;         /* ~6.0 giây */
    IWDG_KR    = 0xAAAAU;       /* Reload */
    IWDG_KR    = 0xCCCCU;       /* Start IWDG */
}

void iwdg_kick(void) {
    IWDG_KR = 0xAAAAU;
}
