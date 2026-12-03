#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>

#define OLED_ADDR 0x3C

void oled_display_on(uint8_t on);
void oled_init(void);
void oled_clear(void);
void oled_clear_to_eol_2x(uint8_t col, uint8_t page);
void oled_set_cursor(uint8_t col, uint8_t page);

// 1x (Normal) Yazım Fonksiyonları
void oled_print_char(char c);

// 2x (Büyük) Yazım ve Grafik Fonksiyonları (Son X koordinatını döndürür)
void oled_print_char_2x(uint8_t col, uint8_t page, char c);
uint8_t oled_print_str(uint8_t col, uint8_t page, const char *str);
void oled_clear_area_2x(uint8_t col_start, uint8_t col_end, uint8_t page);
uint8_t oled_print_str_2x(uint8_t col, uint8_t page, const char *str);
uint8_t oled_print_int_2x(uint8_t col, uint8_t page, int32_t val);
uint8_t oled_print_fixed_2x(uint8_t col, uint8_t page, int32_t val, uint8_t decimals);

// İkon / Gösterge Fonksiyonları
void oled_draw_signal_2x(uint8_t col, uint8_t page, uint8_t level);
void oled_draw_battery_2x(uint8_t col, uint8_t page, uint8_t percent);

#endif
