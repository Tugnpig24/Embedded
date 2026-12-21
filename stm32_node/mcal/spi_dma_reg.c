#include "stm32f103_regs.h"
#include "rtos.h"

/* Cờ RTOS báo hiệu DMA1_Channel3 đã bắn xong dữ liệu SPI1 ra LCD TFT */
static rtos_event_t s_dma_ev;
#define EVT_SPI1_DMA_TC (1U << 0)

void spi1_dma_init(void) {
    rtos_event_init(&s_dma_ev);

    RCC_AHBENR  |= (1U << 0);                   /* DMA1EN */
    RCC_APB2ENR |= (1U << 0) | (1U << 2) | (1U << 3) | (1U << 12); /* AFIO | IOPA | IOPB | SPI1EN */

    /* Remap SPI1 -> PB3 (SCK), PB4 (MISO, dung lam CS), PB5 (MOSI); giu SWD, giai phong PB3/PB4/PA15 */
    AFIO_MAPR = (AFIO_MAPR & ~(7U << 24)) | (2U << 24) | 1U;  /* SWJ_CFG=010 | SPI1_REMAP=1 */

    /* PB3 (SCK): AF-PP 50MHz, PB4 (LCD_CS): Output PP 50MHz, PB5 (MOSI): AF-PP 50MHz */
    GPIOB_CRL &= ~((0xFU << 12) | (0xFU << 16) | (0xFU << 20));
    GPIOB_CRL |=  ((0xBU << 12) | (0x3U << 16) | (0xBU << 20));
    GPIOB_BSRR =  (1U << 4);                    /* CS HIGH */

    /* PB12 (LCD_DC), PB13 (LCD_RST): Output PP 50MHz */
    GPIOB_CRH &= ~((0xFU << 16) | (0xFU << 20));
    GPIOB_CRH |=  ((0x3U << 16) | (0x3U << 20));
    GPIOB_BSRR =  (1U << 12) | (1U << 13);

    /* SPI1: Master, fPCLK/2 (4 MHz @ 8MHz HSI), CPOL=0, CPHA=0, SSM=1, SSI=1, 8-bit */
    SPI1_CR1 = (1U << 9) | (1U << 8) | (1U << 2) | (1U << 6);
    SPI1_CR2 = 0;

    NVIC_ISER0 |= (1U << 13);                   /* DMA1_Channel3_IRQn = IRQ 13 */
}

void spi1_write_byte(uint8_t b) {
    while (!(SPI1_SR & (1U << 1)));             /* Chờ TXE */
    SPI1_DR = b;
    while (!(SPI1_SR & (1U << 1)));             /* Chờ byte rời TX buffer vào shift reg */
    while (SPI1_SR & (1U << 7));                /* Chờ BSY = 0 (đủ 8 xung SCK!) */
    (void)SPI1_DR;
    (void)SPI1_SR;
}

/* Đẩy count pixel 16-bit RGB565 qua DMA1_Channel3, nhường CPU cho các Task khác! */
void spi1_dma_transfer16(const uint16_t *src, uint16_t count, uint8_t mem_inc) {
    if (count == 0) return;

    while (SPI1_SR & (1U << 7));                /* Đảm bảo SPI1 rảnh */

    /* Chuyển SPI1 sang khung 16-bit (DFF = bit 11) + bật TXDMAEN */
    SPI1_CR1 &= ~(1U << 6);                     /* SPE = 0 */
    SPI1_CR1 |=  (1U << 11);                    /* DFF = 1 (16-bit) */
    SPI1_CR2 |=  (1U << 1);                     /* TXDMAEN = 1 */
    SPI1_CR1 |=  (1U << 6);                     /* SPE = 1 */

    rtos_event_clear(&s_dma_ev, EVT_SPI1_DMA_TC);

    DMA1_CCR3   = 0;
    DMA1_IFCR   = (0xFU << 8);                  /* Clear Channel 3 flags */
    DMA1_CPAR3  = (uint32_t)&SPI1_DR;
    DMA1_CMAR3  = (uint32_t)src;
    DMA1_CNDTR3 = count;

    /* MSIZE=16b(01<<10) | PSIZE=16b(01<<8) | MINC(opt) | DIR=Mem->Periph(1<<4) | TCIE(1<<1) | EN(1) */
    uint32_t ccr = (1U << 10) | (1U << 8) | (1U << 4) | (1U << 1) | 1U;
    if (mem_inc) ccr |= (1U << 7);
    DMA1_CCR3 = ccr;

    /* Task_LCD đi ngủ trên Cờ RTOS chờ ngắt DMA bắn xong */
    (void)rtos_event_wait(&s_dma_ev, EVT_SPI1_DMA_TC, 1, 1, 200);

    DMA1_CCR3 = 0;
    while (SPI1_SR & (1U << 7));                /* Chờ nốt byte cuối rời shift reg */

    /* Trả SPI1 về 8-bit bình thường */
    SPI1_CR1 &= ~(1U << 6);
    SPI1_CR2 &= ~(1U << 1);
    SPI1_CR1 &= ~(1U << 11);
    SPI1_CR1 |=  (1U << 6);
}

void DMA1_Channel3_IRQHandler(void) {
    if (DMA1_ISR & (1U << 9)) {                 /* TCIF3 */
        DMA1_IFCR = (0xFU << 8);
        DMA1_CCR3 &= ~1U;
        rtos_event_set(&s_dma_ev, EVT_SPI1_DMA_TC);
    }
}
