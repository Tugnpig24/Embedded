#ifndef ILI9341_H
#define ILI9341_H

#include <stdint.h>

/* Chế độ ngang (Landscape) 320x240 cho Dashboard 6 ô cảm biến */
#define LCD_WIDTH       320U
#define LCD_HEIGHT      240U

/* Bảng màu RGB565 */
#define RGB565_BLACK    0x0000U
#define RGB565_WHITE    0xFFFFU
#define RGB565_NAVY     0x000FU
#define RGB565_DARKBG   0x1084U
#define RGB565_CARD     0x18E6U
#define RGB565_CYAN     0x07FFU
#define RGB565_GREEN    0x07E0U
#define RGB565_YELLOW   0xFFE0U
#define RGB565_ORANGE   0xFD20U
#define RGB565_RED      0xF800U
#define RGB565_GRAY     0x8410U

void ili9341_init(void);
void ili9341_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ili9341_draw_str(uint16_t x, uint16_t y, const char *s,
                      uint16_t fg, uint16_t bg, uint8_t scale);
void ili9341_draw_int(uint16_t x, uint16_t y, int32_t val,
                      uint16_t fg, uint16_t bg, uint8_t scale);
void ili9341_draw_fixed2(uint16_t x, uint16_t y, int32_t val_x100,
                         uint16_t fg, uint16_t bg, uint8_t scale);

void ili9341_draw_int_w(uint16_t x, uint16_t y, int32_t val, uint8_t width,
                        uint16_t fg, uint16_t bg, uint8_t scale);
void ili9341_draw_fixed2_w(uint16_t x, uint16_t y, int32_t val_x100, uint8_t width,
                           uint16_t fg, uint16_t bg, uint8_t scale);

#endif
