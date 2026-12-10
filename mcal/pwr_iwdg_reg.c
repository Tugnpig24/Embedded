#include "stm32f103_regs.h"
#include "rtos.h"

extern rtos_event_t g_sys_events;
#define SYS_EVT_USER_WAKE   (1U << 0)

void board_io_init(void) {
    RCC_APB2ENR |= (1U << 0) | (1U << 2) | (1U << 3) | (1U << 4); /* AFIO | IOPA | IOPB | IOPC */

    /* PC13: LED Status (Active LOW) */
    GPIOC_CRH &= ~(0xFU << 20);
    GPIOC_CRH |=  (0x2U << 20);
    GPIOC_BSRR =  (1U << 13);

    /* PB8: LCD Backlight LED (nối chân LED của 2.4" TFT v1.3 -> Q1 transistor có sẵn trên màn!) */
    GPIOB_CRH &= ~(0xFU << 0);
    GPIOB_CRH |=  (0x2U << 0);  /* Output Push-Pull 2MHz */
    GPIOB_BSRR =  (1U << 8);    /* Bật sáng đèn nền lúc khởi động */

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

void board_led_toggle(void) {
    GPIOC_ODR ^= (1U << 13);
}

void board_lcd_backlight(uint8_t on) {
    if (on) GPIOB_BSRR = (1U << 8);
    else    GPIOB_BSRR = (1U << (8 + 16));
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
