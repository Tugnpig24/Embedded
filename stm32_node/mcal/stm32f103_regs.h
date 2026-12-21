#ifndef STM32F103_REGS_H
#define STM32F103_REGS_H

#include <stdint.h>

#define REG32(addr)     (*(volatile uint32_t *)(addr))

/* ====== NVIC, SCB, DBGMCU ====== */
#define NVIC_ISER0      REG32(0xE000E100U)
#define NVIC_ISER1      REG32(0xE000E104U)
#define SCB_SCR         REG32(0xE000ED10U)
#define DBGMCU_CR       REG32(0xE0042004U)

/* ====== RCC (0x40021000) ====== */
#define RCC_CSR         REG32(0x40021024U)
#define RCC_AHBENR      REG32(0x40021014U)
#define RCC_APB2ENR     REG32(0x40021018U)
#define RCC_APB1ENR     REG32(0x4002101CU)

/* ====== TIM4 (0x40000800, APB1) - PWM đèn nền LCD trên PB8 = TIM4_CH3 ====== */
#define TIM4_CR1        REG32(0x40000800U)
#define TIM4_DIER       REG32(0x4000080CU)
#define TIM4_SR         REG32(0x40000810U)
#define TIM4_EGR        REG32(0x40000814U)
#define TIM4_CCMR2      REG32(0x4000081CU)
#define TIM4_CCER       REG32(0x40000820U)
#define TIM4_PSC        REG32(0x40000828U)
#define TIM4_ARR        REG32(0x4000082CU)
#define TIM4_CCR3       REG32(0x4000083CU)

/* ====== AFIO & EXTI ====== */
#define AFIO_MAPR       REG32(0x40010004U)
#define AFIO_EXTICR1    REG32(0x40010008U)
#define EXTI_IMR        REG32(0x40010400U)
#define EXTI_RTSR       REG32(0x40010408U)
#define EXTI_FTSR       REG32(0x4001040CU)
#define EXTI_PR         REG32(0x40010414U)

/* ====== GPIOA, GPIOB, GPIOC ====== */
#define GPIOA_CRL       REG32(0x40010800U)
#define GPIOA_CRH       REG32(0x40010804U)
#define GPIOA_IDR       REG32(0x40010808U)
#define GPIOA_ODR       REG32(0x4001080CU)
#define GPIOA_BSRR      REG32(0x40010810U)

#define GPIOB_CRL       REG32(0x40010C00U)
#define GPIOB_CRH       REG32(0x40010C04U)
#define GPIOB_IDR       REG32(0x40010C08U)
#define GPIOB_ODR       REG32(0x40010C0CU)
#define GPIOB_BSRR      REG32(0x40010C10U)

#define GPIOC_CRH       REG32(0x40011004U)
#define GPIOC_ODR       REG32(0x4001100CU)
#define GPIOC_BSRR      REG32(0x40011010U)

/* ====== USART1 (PA9/PA10 -> SenseAir S8) ====== */
#define USART1_SR       REG32(0x40013800U)
#define USART1_DR       REG32(0x40013804U)
#define USART1_BRR      REG32(0x40013808U)
#define USART1_CR1      REG32(0x4001380CU)

/* ====== USART2 (PA2/PA3 -> Winsen ZH03B) ====== */
#define USART2_SR       REG32(0x40004400U)
#define USART2_DR       REG32(0x40004404U)
#define USART2_BRR      REG32(0x40004408U)
#define USART2_CR1      REG32(0x4000440CU)

/* ====== USART3 (PB10/PB11 -> ESP32 Gateway / RS485 PB1) ====== */
#define USART3_SR       REG32(0x40004800U)
#define USART3_DR       REG32(0x40004804U)
#define USART3_BRR      REG32(0x40004808U)
#define USART3_CR1      REG32(0x4000480CU)

/* ====== I2C1 (PB6/PB7 -> SHT31, SGP40, BME680, BH1750) ====== */
#define I2C1_CR1        REG32(0x40005400U)
#define I2C1_CR2        REG32(0x40005404U)
#define I2C1_OAR1       REG32(0x40005408U)
#define I2C1_DR         REG32(0x40005410U)
#define I2C1_SR1        REG32(0x40005414U)
#define I2C1_SR2        REG32(0x40005418U)
#define I2C1_CCR        REG32(0x4000541CU)
#define I2C1_TRISE      REG32(0x40005420U)

/* ====== SPI1 (0x40013000) & DMA1_Channel3 (0x40020030) -> LCD TFT 240x320 ====== */
#define SPI1_CR1        REG32(0x40013000U)
#define SPI1_CR2        REG32(0x40013004U)
#define SPI1_SR         REG32(0x40013008U)
#define SPI1_DR         REG32(0x4001300CU)

#define DMA1_ISR        REG32(0x40020000U)
#define DMA1_IFCR       REG32(0x40020004U)
#define DMA1_CCR3       REG32(0x40020030U)
#define DMA1_CNDTR3     REG32(0x40020034U)
#define DMA1_CPAR3      REG32(0x40020038U)
#define DMA1_CMAR3      REG32(0x4002003CU)

/* ====== IWDG (0x40003000) ====== */
#define IWDG_KR         REG32(0x40003000U)
#define IWDG_PR         REG32(0x40003004U)
#define IWDG_RLR        REG32(0x40003008U)

/* ====== MCAL Prototypes ====== */
void     usart1_init_9600(void);
void     usart1_send(const uint8_t *data, uint16_t len);
int      usart1_read_byte(uint8_t *out);

void     usart2_init_9600(void);
void     usart2_send(const uint8_t *data, uint16_t len);
int      usart2_read_byte(uint8_t *out);

void     usart3_init_115200(void);
void     usart3_send(const uint8_t *data, uint16_t len);
int      usart3_read_byte(uint8_t *out);

void     i2c1_init_100khz(void);
void     i2c1_recover(void);
int      i2c1_probe(uint8_t addr7);
int      i2c1_write(uint8_t addr7, const uint8_t *buf, uint16_t len);
int      i2c1_read(uint8_t addr7, uint8_t *buf, uint16_t len);
int      i2c1_write_read(uint8_t addr7, const uint8_t *wbuf, uint16_t wlen,
                         uint8_t *rbuf, uint16_t rlen);

void     spi1_dma_init(void);
void     spi1_write_byte(uint8_t b);
void     spi1_dma_transfer16(const uint16_t *src, uint16_t count, uint8_t mem_inc);

void     board_io_init(void);
uint8_t  board_get_node_id(void);
void     board_led_toggle(void);
void     board_alarm_led(uint8_t state);   /* PB9: LED canh bao ngoai (noi qua tro 330R toi GND), 1 = sang */
void     board_lcd_backlight(uint8_t on);
void     board_lcd_set_brightness(uint8_t percent);   /* 0..100 %, PWM TIM4_CH3 */
void     iwdg_init_6s(void);
void     iwdg_kick(void);

#endif
