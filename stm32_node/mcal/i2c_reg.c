#include "stm32f103_regs.h"
#include "rtos.h"

/* =========================================================================
 * Self-Healing Open-Drain I2C1 Master trên PB6 (SCL) & PB7 (SDA)
 * - Tự phát hiện SDA bị Slave kẹp LOW trước mỗi START -> phát 9 xung SCL gỡ kẹt ngay!
 * - Khóa lập lịch ngắn (rtos_sched_lock) trong khung byte (~0.3 ms) để sóng sạch,
 *   trong khi các ISR UART1/2/3 vẫn nhận dữ liệu 100% không mất byte.
 * ========================================================================= */

#define SCL_HIGH()      (GPIOB_BSRR = (1U << 6))
#define SCL_LOW()       (GPIOB_BSRR = (1U << (6 + 16)))
#define SDA_HIGH()      (GPIOB_BSRR = (1U << 7))
#define SDA_LOW()       (GPIOB_BSRR = (1U << (7 + 16)))

#define READ_SCL()      ((GPIOB_IDR >> 6) & 1U)
#define READ_SDA()      ((GPIOB_IDR >> 7) & 1U)

/* Delay ~6 us @ HSI 8 MHz -> ~80 kHz (bền nhiễu hơn trên dây breadboard dài) */
static inline void i2c_dly(void) {
    __asm__ volatile (
        "nop\nnop\nnop\nnop\nnop\nnop\nnop\nnop\n"
        "nop\nnop\nnop\nnop\nnop\nnop\nnop\nnop\n"
        "nop\nnop\nnop\nnop\nnop\nnop\nnop\nnop\n"
        "nop\nnop\nnop\nnop\nnop\nnop\nnop\nnop\n"
    );
}

static void scl_high_wait(void) {
    SCL_HIGH();
    uint32_t t = 2500U;
    while (!READ_SCL() && --t);
    i2c_dly();
}

void i2c1_init_100khz(void) {
    RCC_APB1ENR &= ~(1U << 21); /* Tắt silicon I2C1 để tránh xung đột */
    RCC_APB2ENR |=  (1U << 3);  /* IOPBEN */

    /* PB6 (SCL), PB7 (SDA): GPIO Output Open-Drain 50 MHz (0x7) */
    GPIOB_CRL &= ~((0xFU << 24) | (0xFU << 28));
    GPIOB_CRL |=  ((0x7U << 24) | (0x7U << 28));

    SDA_HIGH();
    SCL_HIGH();
    i2c_dly();
}

static void i2c1_recover_raw(void) {
    SDA_HIGH();
    i2c_dly();
    for (int i = 0; i < 9; i++) {
        SCL_LOW();
        i2c_dly();
        scl_high_wait();
        if (READ_SDA()) break; /* Slave đã nhả SDA! */
    }
    /* Phát xung STOP sạch */
    SCL_LOW();
    SDA_LOW();
    i2c_dly();
    scl_high_wait();
    SDA_HIGH();
    i2c_dly();
}

void i2c1_recover(void) {
    rtos_sched_lock();
    i2c1_init_100khz();
    i2c1_recover_raw();
    rtos_sched_unlock();
}

static void i2c_start(void) {
    SDA_HIGH();
    scl_high_wait();
    /* Self-healing: nếu Slave đang kẹp SDA = LOW do nhiễu -> gỡ kẹt tức thì! */
    if (!READ_SDA()) {
        i2c1_recover_raw();
        SDA_HIGH();
        scl_high_wait();
    }
    SDA_LOW();
    i2c_dly();
    SCL_LOW();
    i2c_dly();
}

static void i2c_stop(void) {
    SCL_LOW();
    SDA_LOW();
    i2c_dly();
    scl_high_wait();
    SDA_HIGH();
    i2c_dly();
}

static int i2c_tx_byte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        if ((b >> i) & 1U) SDA_HIGH();
        else               SDA_LOW();
        i2c_dly();
        scl_high_wait();
        SCL_LOW();
        i2c_dly();
    }
    SDA_HIGH();
    i2c_dly();
    scl_high_wait();
    uint32_t nack = READ_SDA();
    SCL_LOW();
    i2c_dly();
    return nack ? -1 : 0;
}

static uint8_t i2c_rx_byte(uint8_t ack) {
    uint8_t val = 0;
    SDA_HIGH();
    for (int i = 7; i >= 0; i--) {
        i2c_dly();
        scl_high_wait();
        val = (uint8_t)((val << 1) | READ_SDA());
        SCL_LOW();
    }
    if (ack) SDA_LOW();
    else     SDA_HIGH();
    i2c_dly();
    scl_high_wait();
    SCL_LOW();
    SDA_HIGH();
    i2c_dly();
    return val;
}

int i2c1_probe(uint8_t addr7) {
    rtos_sched_lock();
    if (!READ_SCL() && !READ_SDA()) {
        rtos_sched_unlock();
        return 0;
    }
    i2c_start();
    int r = i2c_tx_byte((uint8_t)(addr7 << 1));
    i2c_stop();
    rtos_sched_unlock();
    return (r == 0) ? 1 : 0;
}

int i2c1_write(uint8_t addr7, const uint8_t *buf, uint16_t len) {
    rtos_sched_lock();
    i2c_start();
    if (i2c_tx_byte((uint8_t)(addr7 << 1)) < 0) {
        i2c_stop();
        rtos_sched_unlock();
        return -1;
    }
    for (uint16_t i = 0; i < len; i++) {
        if (i2c_tx_byte(buf[i]) < 0) {
            i2c_stop();
            rtos_sched_unlock();
            return -1;
        }
    }
    i2c_stop();
    rtos_sched_unlock();
    return 0;
}

int i2c1_read(uint8_t addr7, uint8_t *buf, uint16_t len) {
    if (len == 0) return 0;
    rtos_sched_lock();
    i2c_start();
    if (i2c_tx_byte((uint8_t)((addr7 << 1) | 1U)) < 0) {
        i2c_stop();
        rtos_sched_unlock();
        return -1;
    }
    for (uint16_t i = 0; i < len; i++) {
        buf[i] = i2c_rx_byte((i < (uint16_t)(len - 1U)) ? 1U : 0U);
    }
    i2c_stop();
    rtos_sched_unlock();
    return 0;
}

int i2c1_write_read(uint8_t addr7, const uint8_t *wbuf, uint16_t wlen,
                    uint8_t *rbuf, uint16_t rlen) {
    rtos_sched_lock();
    i2c_start();
    if (i2c_tx_byte((uint8_t)(addr7 << 1)) < 0) {
        i2c_stop();
        rtos_sched_unlock();
        return -1;
    }
    for (uint16_t i = 0; i < wlen; i++) {
        if (i2c_tx_byte(wbuf[i]) < 0) {
            i2c_stop();
            rtos_sched_unlock();
            return -1;
        }
    }
    i2c_start();
    if (i2c_tx_byte((uint8_t)((addr7 << 1) | 1U)) < 0) {
        i2c_stop();
        rtos_sched_unlock();
        return -1;
    }
    for (uint16_t i = 0; i < rlen; i++) {
        rbuf[i] = i2c_rx_byte((i < (uint16_t)(rlen - 1U)) ? 1U : 0U);
    }
    i2c_stop();
    rtos_sched_unlock();
    return 0;
}
