#include "stm32f103_regs.h"

#define RX_BUF_SIZE 64U

typedef struct {
    volatile uint8_t buf[RX_BUF_SIZE];
    volatile uint8_t head;
    volatile uint8_t tail;
} ringbuf_t;

static ringbuf_t s_rx1;
static ringbuf_t s_rx2;
static ringbuf_t s_rx3;

static inline void rb_push(ringbuf_t *rb, uint8_t b) {
    uint8_t next = (uint8_t)((rb->head + 1U) & (RX_BUF_SIZE - 1U));
    if (next != rb->tail) {
        rb->buf[rb->head] = b;
        rb->head = next;
    }
}

static inline int rb_pop(ringbuf_t *rb, uint8_t *out) {
    if (rb->tail == rb->head) return 0;
    *out = rb->buf[rb->tail];
    rb->tail = (uint8_t)((rb->tail + 1U) & (RX_BUF_SIZE - 1U));
    return 1;
}

/* ====== USART1: PA9(TX), PA10(RX) @ 9600 bps -> SenseAir S8 ====== */
void usart1_init_9600(void) {
    RCC_APB2ENR |= (1U << 2) | (1U << 14);
    GPIOA_CRH &= ~((0xFU << 4) | (0xFU << 8));
    GPIOA_CRH |=  ((0xBU << 4) | (0x8U << 8));
    GPIOA_ODR |=  (1U << 10);

    USART1_BRR = 0x0341U;
    USART1_CR1 = (1U << 13) | (1U << 5) | (1U << 3) | (1U << 2);
    NVIC_ISER1 |= (1U << 5); /* IRQ 37 */
}

void usart1_send(const uint8_t *data, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        while (!(USART1_SR & (1U << 7)));
        USART1_DR = data[i];
    }
}

int usart1_read_byte(uint8_t *out) { return rb_pop(&s_rx1, out); }

void USART1_IRQHandler(void) {
    if (USART1_SR & ((1U << 5) | (1U << 3))) {
        rb_push(&s_rx1, (uint8_t)USART1_DR);
    }
}

/* ====== USART2: PA2(TX), PA3(RX) @ 9600 bps -> Winsen ZH03B ====== */
void usart2_init_9600(void) {
    RCC_APB2ENR |= (1U << 2);
    RCC_APB1ENR |= (1U << 17);
    GPIOA_CRL &= ~((0xFU << 8) | (0xFU << 12));
    GPIOA_CRL |=  ((0xBU << 8) | (0x8U << 12));
    GPIOA_ODR |=  (1U << 3);

    USART2_BRR = 0x0341U;
    USART2_CR1 = (1U << 13) | (1U << 5) | (1U << 3) | (1U << 2);
    NVIC_ISER1 |= (1U << 6); /* IRQ 38 */
}

void usart2_send(const uint8_t *data, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        while (!(USART2_SR & (1U << 7)));
        USART2_DR = data[i];
    }
}

int usart2_read_byte(uint8_t *out) { return rb_pop(&s_rx2, out); }

void USART2_IRQHandler(void) {
    if (USART2_SR & ((1U << 5) | (1U << 3))) {
        rb_push(&s_rx2, (uint8_t)USART2_DR);
    }
}

/* ====== USART3: PB10(TX), PB11(RX), PB1(RS485 DE/RE) @ 115200 bps -> ESP32 Gateway ====== */
void usart3_init_115200(void) {
    RCC_APB2ENR |= (1U << 3);  /* IOPBEN */
    RCC_APB1ENR |= (1U << 18); /* USART3EN */

    /* PB1: RS485 DE/RE Output Push-Pull 10MHz (LOW = Receive mặc định) */
    GPIOB_CRL &= ~(0xFU << 4);
    GPIOB_CRL |=  (0x1U << 4);
    GPIOB_BSRR =  (1U << (1 + 16));

    /* PB10(TX): AF-PP 50MHz, PB11(RX): Input Pull-Up */
    GPIOB_CRH &= ~((0xFU << 8) | (0xFU << 12));
    GPIOB_CRH |=  ((0xBU << 8) | (0x8U << 12));
    GPIOB_ODR |=  (1U << 11);

    USART3_BRR = 0x0045U;      /* 8MHz / (16 * 115200) = 4.34 -> 0x45 */
    USART3_CR1 = (1U << 13) | (1U << 5) | (1U << 3) | (1U << 2);
    NVIC_ISER1 |= (1U << 7);   /* IRQ 39 */
}

void usart3_send(const uint8_t *data, uint16_t len) {
    GPIOB_BSRR = (1U << 1);    /* RS485 DE = HIGH (Transmit) */
    for (uint16_t i = 0; i < len; i++) {
        while (!(USART3_SR & (1U << 7)));
        USART3_DR = data[i];
    }
    while (!(USART3_SR & (1U << 6))); /* Chờ TC (Transmission Complete) trước khi hạ DE */
    GPIOB_BSRR = (1U << (1 + 16));    /* RS485 DE = LOW (Receive) */
}

int usart3_read_byte(uint8_t *out) { return rb_pop(&s_rx3, out); }

void USART3_IRQHandler(void) {
    if (USART3_SR & ((1U << 5) | (1U << 3))) {
        rb_push(&s_rx3, (uint8_t)USART3_DR);
    }
}
