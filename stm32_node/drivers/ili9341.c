#include "ili9341.h"
#include "stm32f103_regs.h"
#include "rtos.h"

/* Điều khiển chân PB4 (CS), PB12 (DC), PB13 (RST) trực tiếp qua BSRR */
#define LCD_CS_LOW()    (GPIOB_BSRR = (1U << (4 + 16)))
#define LCD_CS_HIGH()   (GPIOB_BSRR = (1U << 4))
#define LCD_DC_CMD()    (GPIOB_BSRR = (1U << (12 + 16)))
#define LCD_DC_DATA()   (GPIOB_BSRR = (1U << 12))
#define LCD_RST_LOW()   (GPIOB_BSRR = (1U << (13 + 16)))
#define LCD_RST_HIGH()  (GPIOB_BSRR = (1U << 13))

/* Font 5x7 gọn nhẹ cho các ký tự cần thiết (ASCII 32..90: chữ in hoa, số, ký hiệu) */
static const uint8_t font5x7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /* 32 ' ' */
    {0x00,0x00,0x5F,0x00,0x00}, /* 33 '!' */
    {0x00,0x07,0x00,0x07,0x00}, /* 34 '"' */
    {0x14,0x7F,0x14,0x7F,0x14}, /* 35 '#' */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* 36 '$' */
    {0x23,0x13,0x08,0x64,0x62}, /* 37 '%' */
    {0x36,0x49,0x55,0x22,0x50}, /* 38 '&' */
    {0x00,0x05,0x03,0x00,0x00}, /* 39 ''' */
    {0x00,0x1C,0x22,0x41,0x00}, /* 40 '(' */
    {0x00,0x41,0x22,0x1C,0x00}, /* 41 ')' */
    {0x14,0x08,0x3E,0x08,0x14}, /* 42 '*' */
    {0x08,0x08,0x3E,0x08,0x08}, /* 43 '+' */
    {0x00,0x50,0x30,0x00,0x00}, /* 44 ',' */
    {0x08,0x08,0x08,0x08,0x08}, /* 45 '-' */
    {0x00,0x60,0x60,0x00,0x00}, /* 46 '.' */
    {0x20,0x10,0x08,0x04,0x02}, /* 47 '/' */
    {0x3E,0x51,0x49,0x45,0x3E}, /* 48 '0' */
    {0x00,0x42,0x7F,0x40,0x00}, /* 49 '1' */
    {0x42,0x61,0x51,0x49,0x46}, /* 50 '2' */
    {0x21,0x41,0x45,0x4B,0x31}, /* 51 '3' */
    {0x18,0x14,0x12,0x7F,0x10}, /* 52 '4' */
    {0x27,0x45,0x45,0x45,0x39}, /* 53 '5' */
    {0x3C,0x4A,0x49,0x49,0x30}, /* 54 '6' */
    {0x01,0x71,0x09,0x05,0x03}, /* 55 '7' */
    {0x36,0x49,0x49,0x49,0x36}, /* 56 '8' */
    {0x06,0x49,0x49,0x29,0x1E}, /* 57 '9' */
    {0x00,0x36,0x36,0x00,0x00}, /* 58 ':' */
    {0x00,0x56,0x36,0x00,0x00}, /* 59 ';' */
    {0x08,0x14,0x22,0x41,0x00}, /* 60 '<' */
    {0x14,0x14,0x14,0x14,0x14}, /* 61 '=' */
    {0x00,0x41,0x22,0x14,0x08}, /* 62 '>' */
    {0x02,0x01,0x51,0x09,0x06}, /* 63 '?' */
    {0x32,0x49,0x79,0x41,0x3E}, /* 64 '@' */
    {0x7E,0x11,0x11,0x11,0x7E}, /* 65 'A' */
    {0x7F,0x49,0x49,0x49,0x36}, /* 66 'B' */
    {0x3E,0x41,0x41,0x41,0x22}, /* 67 'C' */
    {0x7F,0x41,0x41,0x22,0x1C}, /* 68 'D' */
    {0x7F,0x49,0x49,0x49,0x41}, /* 69 'E' */
    {0x7F,0x09,0x09,0x09,0x01}, /* 70 'F' */
    {0x3E,0x41,0x49,0x49,0x7A}, /* 71 'G' */
    {0x7F,0x08,0x08,0x08,0x7F}, /* 72 'H' */
    {0x00,0x41,0x7F,0x41,0x00}, /* 73 'I' */
    {0x20,0x40,0x41,0x3F,0x01}, /* 74 'J' */
    {0x7F,0x08,0x14,0x22,0x41}, /* 75 'K' */
    {0x7F,0x40,0x40,0x40,0x40}, /* 76 'L' */
    {0x7F,0x02,0x0C,0x02,0x7F}, /* 77 'M' */
    {0x7F,0x04,0x08,0x10,0x7F}, /* 78 'N' */
    {0x3E,0x41,0x41,0x41,0x3E}, /* 79 'O' */
    {0x7F,0x09,0x09,0x09,0x06}, /* 80 'P' */
    {0x3E,0x41,0x51,0x21,0x5E}, /* 81 'Q' */
    {0x7F,0x09,0x19,0x29,0x46}, /* 82 'R' */
    {0x46,0x49,0x49,0x49,0x31}, /* 83 'S' */
    {0x01,0x01,0x7F,0x01,0x01}, /* 84 'T' */
    {0x3F,0x40,0x40,0x40,0x3F}, /* 85 'U' */
    {0x1F,0x20,0x40,0x20,0x1F}, /* 86 'V' */
    {0x3F,0x40,0x38,0x40,0x3F}, /* 87 'W' */
    {0x63,0x14,0x08,0x14,0x63}, /* 88 'X' */
    {0x07,0x08,0x70,0x08,0x07}, /* 89 'Y' */
    {0x61,0x51,0x49,0x45,0x43}, /* 90 'Z' */
};

static void lcd_cmd(uint8_t cmd) {
    LCD_DC_CMD();
    LCD_CS_LOW();
    spi1_write_byte(cmd);
    LCD_CS_HIGH();
}

static void lcd_data(uint8_t d) {
    LCD_DC_DATA();
    LCD_CS_LOW();
    spi1_write_byte(d);
    LCD_CS_HIGH();
}

static void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    LCD_CS_LOW();
    LCD_DC_CMD();  spi1_write_byte(0x2AU);
    LCD_DC_DATA(); spi1_write_byte((uint8_t)(x0 >> 8)); spi1_write_byte((uint8_t)x0);
                   spi1_write_byte((uint8_t)(x1 >> 8)); spi1_write_byte((uint8_t)x1);

    LCD_DC_CMD();  spi1_write_byte(0x2BU);
    LCD_DC_DATA(); spi1_write_byte((uint8_t)(y0 >> 8)); spi1_write_byte((uint8_t)y0);
                   spi1_write_byte((uint8_t)(y1 >> 8)); spi1_write_byte((uint8_t)y1);

    LCD_DC_CMD();  spi1_write_byte(0x2CU);
    LCD_DC_DATA();
    /* Giữ CS_LOW để DMA bắn pixel liên tục */
}

void ili9341_init(void) {
    LCD_RST_LOW();
    rtos_delay(30);
    LCD_RST_HIGH();
    rtos_delay(120);

    lcd_cmd(0x01U); /* Software Reset */
    rtos_delay(120);

    /* Full Power & Charge Pump Init cho tấm nền 2.4" TFT 240x320 v1.3 */
    lcd_cmd(0xCBU); lcd_data(0x39U); lcd_data(0x2CU); lcd_data(0x00U); lcd_data(0x34U); lcd_data(0x02U);
    lcd_cmd(0xCFU); lcd_data(0x00U); lcd_data(0xC1U); lcd_data(0x30U);
    lcd_cmd(0xE8U); lcd_data(0x85U); lcd_data(0x00U); lcd_data(0x78U);
    lcd_cmd(0xEAU); lcd_data(0x00U); lcd_data(0x00U);
    lcd_cmd(0xEDU); lcd_data(0x64U); lcd_data(0x03U); lcd_data(0x12U); lcd_data(0x81U);
    lcd_cmd(0xF7U); lcd_data(0x20U);
    lcd_cmd(0xC0U); lcd_data(0x23U);               /* Power Control 1: VRH */
    lcd_cmd(0xC1U); lcd_data(0x10U);               /* Power Control 2: SAP/BT */
    lcd_cmd(0xC5U); lcd_data(0x3EU); lcd_data(0x28U); /* VCM Control 1 */
    lcd_cmd(0xC7U); lcd_data(0x86U);               /* VCM Control 2 */
    lcd_cmd(0x36U); lcd_data(0xE8U);               /* MADCTL: Landscape 320x240 BGR, xoay 180 do */
    lcd_cmd(0x3AU); lcd_data(0x55U);               /* Pixel Format: RGB565 16-bit */
    lcd_cmd(0xB1U); lcd_data(0x00U); lcd_data(0x18U); /* Frame Rate */
    lcd_cmd(0xB6U); lcd_data(0x08U); lcd_data(0x82U); lcd_data(0x27U);

    lcd_cmd(0x11U); /* Sleep Out */
    rtos_delay(120);
    lcd_cmd(0x29U); /* Display ON */
    rtos_delay(30);
}

/* Tô hình chữ nhật siêu tốc bằng DMA1_Channel3 (tốn đúng 2 byte RAM!) */
void ili9341_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT || w == 0 || h == 0) return;
    if (x + w > LCD_WIDTH)  w = (uint16_t)(LCD_WIDTH - x);
    if (y + h > LCD_HEIGHT) h = (uint16_t)(LCD_HEIGHT - y);

    uint32_t total = (uint32_t)w * (uint32_t)h;
    uint16_t c = color;

    lcd_set_window(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    while (total > 0) {
        uint16_t chunk = (total > 65535U) ? 65535U : (uint16_t)total;
        spi1_dma_transfer16(&c, chunk, 0); /* mem_inc = 0 */
        total -= chunk;
    }
    LCD_CS_HIGH();
}

static void ili9341_draw_char(uint16_t x, uint16_t y, char ch,
                              uint16_t fg, uint16_t bg, uint8_t scale) {
    /* Đổi chữ thường sang chữ in hoa để tiết kiệm Flash bảng font */
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    if (ch < 32 || ch > 90) ch = '?';

    const uint8_t *glyph = font5x7[(uint8_t)(ch - 32)];
    if (scale < 1) scale = 1;
    if (scale > 2) scale = 2;

    /* Buffer nhỏ tối đa (6*2) * (8*2) = 192 pixel = 384 bytes trên stack */
    uint16_t pix[192];
    uint16_t cw = (uint16_t)(6U * scale);
    uint16_t ch_h = (uint16_t)(8U * scale);

    for (uint8_t row = 0; row < 8; row++) {
        for (uint8_t col = 0; col < 6; col++) {
            uint8_t on = (col < 5 && row < 7) ? ((glyph[col] >> row) & 1U) : 0U;
            uint16_t color = on ? fg : bg;
            for (uint8_t dy = 0; dy < scale; dy++) {
                for (uint8_t dx = 0; dx < scale; dx++) {
                    uint16_t py = (uint16_t)(row * scale + dy);
                    uint16_t px = (uint16_t)(col * scale + dx);
                    pix[py * cw + px] = color;
                }
            }
        }
    }

    if (x + cw > LCD_WIDTH || y + ch_h > LCD_HEIGHT) return;
    lcd_set_window(x, y, (uint16_t)(x + cw - 1U), (uint16_t)(y + ch_h - 1U));
    spi1_dma_transfer16(pix, (uint16_t)(cw * ch_h), 1); /* mem_inc = 1 */
    LCD_CS_HIGH();
}

void ili9341_draw_str(uint16_t x, uint16_t y, const char *s,
                      uint16_t fg, uint16_t bg, uint8_t scale) {
    uint16_t step = (uint16_t)(6U * scale);
    while (*s) {
        ili9341_draw_char(x, y, *s++, fg, bg, scale);
        x = (uint16_t)(x + step);
        if (x + step > LCD_WIDTH) break;
    }
}

void ili9341_draw_int(uint16_t x, uint16_t y, int32_t val,
                      uint16_t fg, uint16_t bg, uint8_t scale) {
    char buf[14];
    int i = 0;
    uint8_t neg = 0;
    if (val < 0) { neg = 1; val = -val; }
    if (val == 0) {
        buf[i++] = '0';
    } else {
        while (val > 0) {
            buf[i++] = (char)('0' + (val % 10));
            val /= 10;
        }
    }
    if (neg) buf[i++] = '-';

    char out[14];
    int j = 0;
    while (i > 0) out[j++] = buf[--i];
    out[j] = '\0';
    ili9341_draw_str(x, y, out, fg, bg, scale);
}

void ili9341_draw_fixed2(uint16_t x, uint16_t y, int32_t val_x100,
                         uint16_t fg, uint16_t bg, uint8_t scale) {
    char out[16];
    int pos = 0;
    if (val_x100 < 0) {
        out[pos++] = '-';
        val_x100 = -val_x100;
    }
    int32_t whole = val_x100 / 100;
    int32_t frac  = val_x100 % 100;

    char tmp[10];
    int i = 0;
    if (whole == 0) tmp[i++] = '0';
    while (whole > 0) { tmp[i++] = (char)('0' + (whole % 10)); whole /= 10; }
    while (i > 0) out[pos++] = tmp[--i];

    out[pos++] = '.';
    out[pos++] = (char)('0' + (frac / 10));
    out[pos++] = (char)('0' + (frac % 10));
    out[pos]   = '\0';
    ili9341_draw_str(x, y, out, fg, bg, scale);
}

/* ====== Ve so co dem dau cach den du width ky tu: ghi de so cu trong 1 lan ve, khong chop ====== */
static void draw_padded(uint16_t x, uint16_t y, const char *in, uint8_t width,
                        uint16_t fg, uint16_t bg, uint8_t scale) {
    char out[20];
    uint8_t n = 0;
    while (in[n] && n < width && n < 19) { out[n] = in[n]; n++; }
    while (n < width && n < 19) out[n++] = ' ';
    out[n] = '\0';
    ili9341_draw_str(x, y, out, fg, bg, scale);
}

void ili9341_draw_int_w(uint16_t x, uint16_t y, int32_t val, uint8_t width,
                        uint16_t fg, uint16_t bg, uint8_t scale) {
    char buf[14], out[14];
    int i = 0, j = 0;
    uint8_t neg = 0;
    if (val < 0) { neg = 1; val = -val; }
    if (val == 0) buf[i++] = '0';
    while (val > 0) { buf[i++] = (char)('0' + (val % 10)); val /= 10; }
    if (neg) buf[i++] = '-';
    while (i > 0) out[j++] = buf[--i];
    out[j] = '\0';
    draw_padded(x, y, out, width, fg, bg, scale);
}

void ili9341_draw_fixed2_w(uint16_t x, uint16_t y, int32_t val_x100, uint8_t width,
                           uint16_t fg, uint16_t bg, uint8_t scale) {
    char out[16];
    int pos = 0;
    if (val_x100 < 0) { out[pos++] = '-'; val_x100 = -val_x100; }
    int32_t whole = val_x100 / 100, frac = val_x100 % 100;
    char tmp[10];
    int i = 0;
    if (whole == 0) tmp[i++] = '0';
    while (whole > 0) { tmp[i++] = (char)('0' + (whole % 10)); whole /= 10; }
    while (i > 0) out[pos++] = tmp[--i];
    out[pos++] = '.';
    out[pos++] = (char)('0' + (frac / 10));
    out[pos++] = (char)('0' + (frac % 10));
    out[pos] = '\0';
    draw_padded(x, y, out, width, fg, bg, scale);
}
