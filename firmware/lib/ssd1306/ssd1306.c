#include "ssd1306.h"  
#include "i2c_hal.h"

// Standart 5x7 ASCII Font Tablosu (475 Byte Flash kullanır)
const uint8_t font5x7[95][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // 32: ' '
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // 33: '!'
    {0x00, 0x07, 0x00, 0x07, 0x00}, // 34: '"'
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // 35: '#'
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // 36: '$'
    {0x23, 0x13, 0x08, 0x64, 0x62}, // 37: '%'
    {0x36, 0x49, 0x55, 0x22, 0x50}, // 38: '&'
    {0x00, 0x05, 0x03, 0x00, 0x00}, // 39: '''
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // 40: '('
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // 41: ')'
    {0x14, 0x08, 0x3E, 0x08, 0x14}, // 42: '*'
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // 43: '+'
    {0x00, 0x50, 0x30, 0x00, 0x00}, // 44: ','
    {0x08, 0x08, 0x08, 0x08, 0x08}, // 45: '-'
    {0x00, 0x60, 0x60, 0x00, 0x00}, // 46: '.'
    {0x20, 0x10, 0x08, 0x04, 0x02}, // 47: '/'
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 48: '0'
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 49: '1'
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 50: '2'
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 51: '3'
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 52: '4'
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 53: '5'
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 54: '6'
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 55: '7'
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 56: '8'
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 57: '9'
    {0x00, 0x36, 0x36, 0x00, 0x00}, // 58: ':'
    {0x00, 0x56, 0x36, 0x00, 0x00}, // 59: ';'
    {0x08, 0x14, 0x22, 0x41, 0x00}, // 60: '<'
    {0x14, 0x14, 0x14, 0x14, 0x14}, // 61: '='
    {0x00, 0x41, 0x22, 0x14, 0x08}, // 62: '>'
    {0x02, 0x01, 0x51, 0x09, 0x06}, // 63: '?'
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // 64: '@'
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // 65: 'A'
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // 66: 'B'
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // 67: 'C'
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // 68: 'D'
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // 69: 'E'
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // 70: 'F'
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // 71: 'G'
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // 72: 'H'
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // 73: 'I'
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // 74: 'J'
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // 75: 'K'
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // 76: 'L'
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // 77: 'M'
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // 78: 'N'
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 79: 'O'
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // 80: 'P'
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // 81: 'Q'
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // 82: 'R'
    {0x46, 0x49, 0x49, 0x49, 0x31}, // 83: 'S'
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // 84: 'T'
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // 85: 'U'
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // 86: 'V'
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // 87: 'W'
    {0x63, 0x14, 0x08, 0x14, 0x63}, // 88: 'X'
    {0x07, 0x08, 0x70, 0x08, 0x07}, // 89: 'Y'
    {0x61, 0x51, 0x49, 0x45, 0x43}, // 90: 'Z'
    {0x00, 0x7F, 0x41, 0x41, 0x00}, // 91: '['
    {0x02, 0x04, 0x08, 0x10, 0x20}, // 92: '\'
    {0x00, 0x41, 0x41, 0x7F, 0x00}, // 93: ']'
    {0x04, 0x02, 0x01, 0x02, 0x04}, // 94: '^'
    {0x40, 0x40, 0x40, 0x40, 0x40}, // 95: '_'
    {0x00, 0x01, 0x02, 0x04, 0x00}, // 96: '`'
    {0x20, 0x54, 0x54, 0x54, 0x78}, // 97: 'a'
    {0x7F, 0x48, 0x44, 0x44, 0x38}, // 98: 'b'
    {0x38, 0x44, 0x44, 0x44, 0x20}, // 99: 'c'
    {0x38, 0x44, 0x44, 0x48, 0x7F}, // 100: 'd'
    {0x38, 0x54, 0x54, 0x54, 0x18}, // 101: 'e'
    {0x08, 0x7E, 0x09, 0x01, 0x02}, // 102: 'f'
    {0x0C, 0x52, 0x52, 0x52, 0x3E}, // 103: 'g'
    {0x7F, 0x08, 0x04, 0x04, 0x78}, // 104: 'h'
    {0x00, 0x44, 0x7D, 0x40, 0x00}, // 105: 'i'
    {0x20, 0x40, 0x44, 0x3D, 0x00}, // 106: 'j'
    {0x7F, 0x10, 0x28, 0x44, 0x00}, // 107: 'k'
    {0x00, 0x41, 0x7F, 0x40, 0x00}, // 108: 'l'
    {0x7C, 0x04, 0x18, 0x04, 0x78}, // 109: 'm'
    {0x7C, 0x08, 0x04, 0x04, 0x78}, // 110: 'n'
    {0x38, 0x44, 0x44, 0x44, 0x38}, // 111: 'o'
    {0x7C, 0x14, 0x14, 0x14, 0x08}, // 112: 'p'
    {0x08, 0x14, 0x14, 0x18, 0x7C}, // 113: 'q'
    {0x7C, 0x08, 0x04, 0x04, 0x08}, // 114: 'r'
    {0x48, 0x54, 0x54, 0x54, 0x20}, // 115: 's'
    {0x04, 0x3F, 0x44, 0x40, 0x20}, // 116: 't'
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, // 117: 'u'
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, // 118: 'v'
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, // 119: 'w'
    {0x44, 0x28, 0x10, 0x28, 0x44}, // 120: 'x'
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, // 121: 'y'
    {0x44, 0x64, 0x54, 0x4C, 0x44}, // 122: 'z'
    {0x00, 0x08, 0x36, 0x41, 0x00}, // 123: '{'
    {0x00, 0x00, 0x7F, 0x00, 0x00}, // 124: '|'
    {0x00, 0x41, 0x36, 0x08, 0x00}, // 125: '}'
    {0x10, 0x08, 0x08, 0x10, 0x08}  // 126: '~'
};
void oled_cmd(uint8_t cmd) {
    i2c_start(OLED_ADDR);
    i2c_write(0x00); // Kontrol byte: Komut
    i2c_write(cmd);
    i2c_stop();
}

void oled_display_on(uint8_t on) {
    oled_cmd(on ? 0xAF : 0xAE); // 0xAF: Ekranı aç, 0xAE: Ekranı uyku moduna al (~10 uA)
}

void oled_init(void) {
    oled_cmd(0xAE); // Ekranı kapat
    oled_cmd(0xD5); oled_cmd(0x80); // Saat oranı
    oled_cmd(0xA8); oled_cmd(0x1F); // Multiplex: 128x32 için 0x1F (31)
    oled_cmd(0xD3); oled_cmd(0x00); // Display offset
    oled_cmd(0x40);                 // Başlangıç satırı
    oled_cmd(0x8D); oled_cmd(0x14); // Dahili charge pump aktif
    oled_cmd(0x20); oled_cmd(0x02); // Page addressing modu
    oled_cmd(0xA1);                 // Segment remap
    oled_cmd(0xC8);                 // COM tarama yönü
    oled_cmd(0xDA); oled_cmd(0x02); // COM pin donanımı (128x32 için 0x02)
    oled_cmd(0x81); oled_cmd(0x8F); // Kontrast
    oled_cmd(0xD9); oled_cmd(0xF1); // Pre-charge
    oled_cmd(0xDB); oled_cmd(0x40); // VCOMH
    oled_cmd(0xA4);                 // RAM içeriğini göster
    oled_cmd(0xA6);                 // Normal ekran
    oled_cmd(0xAF);                 // Ekranı aç
}

void oled_set_cursor(uint8_t col, uint8_t page) {
    oled_cmd(0xB0 + page);
    oled_cmd(0x00 + (col & 0x0F));
    oled_cmd(0x10 + ((col >> 4) & 0x0F));
}

void oled_clear(void) {
    for (uint8_t page = 0; page < 4; page++) {
        oled_set_cursor(0, page);
        i2c_start(OLED_ADDR);
        i2c_write(0x40); // Veri modu (Tek seferde 128 byte basarak hız kazandırır)
        for (uint8_t col = 0; col < 128; col++) {
            i2c_write(0x00);
        }
        i2c_stop();
    }
}

void oled_print_char(char c) {
    if (c < 32 || c > 126) c = '?';
    uint8_t idx = c - 32;

    i2c_start(OLED_ADDR);
    i2c_write(0x40); // Veri modu
    for (uint8_t i = 0; i < 5; i++) {
        i2c_write(font5x7[idx][i]);
    }
    i2c_write(0x00); // Karakterler arası 1 piksel boşluk
    i2c_stop();
}

// Tek bir byte'ın alt 4 bitini 8 bite (2x dikey) genişletir
uint8_t scale_nibble(uint8_t nibble) {
    uint8_t res = 0;
    if (nibble & 0x01) res |= 0x03;
    if (nibble & 0x02) res |= 0x0C;
    if (nibble & 0x04) res |= 0x30;
    if (nibble & 0x08) res |= 0xC0;
    return res;
}

// 2 Kat Büyük Karakter Yazdırma (10x16 piksel + 2px boşluk = 12px genişlik)
// page parametresi 0 veya 2 olmalıdır (2 sayfa yükseklik kaplar)
void oled_print_char_2x(uint8_t col, uint8_t page, char c) {
    if (c < 32 || c > 126) c = '?';
    uint8_t idx = c - 32;

    // 1. Üst Yarı (page)
    oled_set_cursor(col, page);
    i2c_start(OLED_ADDR);
    i2c_write(0x40);
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t top = scale_nibble(font5x7[idx][i] & 0x0F);
        i2c_write(top); // Yatay 2x için aynı sütunu 2 kez bas
        i2c_write(top);
    }
    i2c_write(0x00); // 2 piksel karakter arası boşluk
    i2c_write(0x00);
    i2c_stop();

    // 2. Alt Yarı (page + 1)
    oled_set_cursor(col, page + 1);
    i2c_start(OLED_ADDR);
    i2c_write(0x40);
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t bot = scale_nibble((font5x7[idx][i] >> 4) & 0x0F);
        i2c_write(bot); // Yatay 2x için aynı sütunu 2 kez bas
        i2c_write(bot);
    }
    i2c_write(0x00); // 2 piksel karakter arası boşluk
    i2c_write(0x00);
    i2c_stop();
}
// Güncellenmiş 2 Kat Büyük Metin Yazdırma (Son X koordinatını döndürür)
uint8_t oled_print_str_2x(uint8_t col, uint8_t page, const char *str) {
    while (*str) {
        if (col > 116) break; // Ekran genişliği (128px) dışına taşmayı önle
        oled_print_char_2x(col, page, *str++);
        col += 12; // Her büyük karakter 12 piksel yer kaplar
    }
    return col;
}


// 1x (5x7) Küçük Metin Yazdırma (Son X koordinatını döndürür, her karakter 6px)
uint8_t oled_print_str(uint8_t col, uint8_t page, const char *str) {
    oled_set_cursor(col, page);
    while (*str) {
        if (col > 122) break;
        oled_print_char(*str++);
        col += 6;
    }
    return col;
}

// Belirli bir X aralığındaki 2x satırı (2 page) temizler (col_end dahil değildir)
void oled_clear_area_2x(uint8_t col_start, uint8_t col_end, uint8_t page) {
    if (col_start >= col_end || col_end > 128) return;
    for (uint8_t p = page; p <= page + 1; p++) {
        oled_set_cursor(col_start, p);
        if (!i2c_start(OLED_ADDR)) return;
        i2c_write(0x40);
        for (uint8_t c = col_start; c < col_end; c++) {
            i2c_write(0x00);
        }
        i2c_stop();
    }
}


// Tam sayı (int32_t) yazdırma - Örn: -125, 0, 4096
// Dönüş değeri: Yazım bittikten sonraki yeni X (col) koordinatı
uint8_t oled_print_int_2x(uint8_t col, uint8_t page, int32_t val) {
    char buf[12]; // 32-bit işaretli tam sayı en fazla 11 karakter + '\0' alır
    uint8_t i = 0;
    uint32_t uval;

    if (val < 0) {
        if (col <= 116) {
            oled_print_char_2x(col, page, '-');
            col += 12;
        }
        uval = (uint32_t)(-val);
    } else {
        uval = (uint32_t)val;
    }

    if (uval == 0) {
        buf[i++] = '0';
    } else {
        while (uval > 0) {
            buf[i++] = (uval % 10) + '0';
            uval /= 10;
        }
    }

    // Basamaklar ters kaydedildiği için sondan başa yazdır
    while (i > 0) {
        if (col > 116) break;
        oled_print_char_2x(col, page, buf[--i]);
        col += 12;
    }
    return col;
}

// Sabit noktalı ondalıklı sayı yazdırma (Float kütüphanesi yükü olmadan)
// val: 100 ile çarpılmış tam sayı (Örn: 24.58°C için 2458 gönderilir)
// decimals: Virgülden sonraki basamak sayısı (1 veya 2)
uint8_t oled_print_fixed_2x(uint8_t col, uint8_t page, int32_t val, uint8_t decimals) {
    if (val < 0) {
        if (col <= 116) {
            oled_print_char_2x(col, page, '-');
            col += 12;
        }
        val = -val;
    }

    int32_t divisor = 1;
    for (uint8_t d = 0; d < decimals; d++) {
        divisor *= 10;
    }

    // Tam kısmı yazdır
    col = oled_print_int_2x(col, page, val / divisor);

    // Nokta işaretini yazdır
    if (decimals > 0 && col <= 116) {
        oled_print_char_2x(col, page, '.');
        col += 12;

        // Ondalık kısmı başındaki sıfırları koruyarak yazdır (Örn: 12.05 -> '0' ve '5')
        int32_t frac = val % divisor;
        for (uint8_t d = 1; d < decimals; d++) {
            divisor /= 10;
            if (frac < divisor && col <= 116) {
                oled_print_char_2x(col, page, '0');
                col += 12;
            }
        }
        col = oled_print_int_2x(col, page, frac);
    }
    return col;
}


// Belirtilen X (col) koordinatından satır sonuna (128px) kadar 2x satırı (2 page) temizler
void oled_clear_to_eol_2x(uint8_t col, uint8_t page) {
    if (col >= 128) return;
    
    for (uint8_t p = page; p <= page + 1; p++) {
        oled_set_cursor(col, p);
        i2c_start(OLED_ADDR);
        i2c_write(0x40);
        for (uint8_t c = col; c < 128; c++) {
            i2c_write(0x00);
        }
        i2c_stop();
    }
}


// 5 Kademeli Sinyal Gücü Barı (16 piksel yükseklik, 16 piksel genişlik)
// level: 0 (sinyal yok) ile 5 (tam sinyal) arası
// page: 0 (üst satır) veya 2 (alt satır)
void oled_draw_signal_2x(uint8_t col, uint8_t page, uint8_t level) {
    // 5 çubuğun alt ve üst sayfa (16-bit) piksel maskeleri
    const uint8_t bar_bot[5] = {0xE0, 0xF8, 0xFE, 0xFF, 0xFF}; // Alt 8 piksel
    const uint8_t bar_top[5] = {0x00, 0x00, 0x00, 0xC0, 0xF8}; // Üst 8 piksel

    // Üst Yarı (page)
    oled_set_cursor(col, page);
    if (!i2c_start(OLED_ADDR)) return;
    i2c_write(0x40);
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t px = (i < level) ? bar_top[i] : 0x00;
        i2c_write(px);
        i2c_write(px);
        i2c_write(0x00); // Çubuklar arası 1px boşluk (Toplam 15px)
    }
    i2c_stop();

    // Alt Yarı (page + 1)
    oled_set_cursor(col, page + 1);
    if (!i2c_start(OLED_ADDR)) return;
    i2c_write(0x40);
    for (uint8_t i = 0; i < 5; i++) {
        // Sinyal yoksa en altta sadece 1 piksel nokta bırakır (0x80)
        uint8_t px = (i < level) ? bar_bot[i] : 0x80;
        i2c_write(px);
        i2c_write(px);
        i2c_write(0x00);
    }
    i2c_stop();
}

// Pil Göstergesi (16 piksel yükseklik, 24 piksel genişlik)
// percent: 0 ile 100 arası doluluk yüzdesi
void oled_draw_battery_2x(uint8_t col, uint8_t page, uint8_t percent) {
    if (percent > 100) percent = 100;
    uint8_t fill_cols = (percent * 18) / 100; // İç doluluk alanı 18 piksel genişliğinde

    for (uint8_t p = 0; p < 2; p++) {
        oled_set_cursor(col, page + p);
        if (!i2c_start(OLED_ADDR)) return;
        i2c_write(0x40);

        // Sol çerçeve (2 piksel kalınlık)
        uint8_t border_edge = (p == 0) ? 0xFC : 0x3F;
        uint8_t border_mid  = (p == 0) ? 0x0C : 0x30;
        uint8_t fill_mask   = (p == 0) ? 0xCC : 0x33;
        uint8_t tip_mask    = (p == 0) ? 0xF0 : 0x0F;

        i2c_write(border_edge);
        i2c_write(border_edge);

        // Orta gövde ve doluluk çubukları (18 piksel)
        for (uint8_t i = 0; i < 18; i++) {
            i2c_write((i < fill_cols) ? fill_mask : border_mid);
        }

        // Sağ çerçeve (2 piksel) + Pil ucu (2 piksel) = Toplam 24 piksel
        i2c_write(border_edge);
        i2c_write(border_edge);
        i2c_write(tip_mask);
        i2c_write(tip_mask);

        i2c_stop();
    }
}
