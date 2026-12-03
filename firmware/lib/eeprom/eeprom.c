#include "eeprom.h"

// STM8S103F3 Flash/EEPROM Kontrol Yazmaçları (RM0016)
#define FLASH_IAPSR (*(volatile uint8_t *)0x505F)
#define FLASH_DUKR  (*(volatile uint8_t *)0x5064)

// Data EEPROM Başlangıç Adresi (0x4000)
#define EEPROM_BASE ((volatile uint8_t *)0x4000)
#define EEPROM_MAGIC 0xA5 // İlk açılış doğrulama imzası
#define EEPROM_TIMEOUT 60000

static uint8_t eeprom_write_byte(uint16_t offset, uint8_t data) {
    // Mevcut değer zaten aynıysa gereksiz yazma yapma (EEPROM ömrünü korur)
    if (EEPROM_BASE[offset] == data) return 1;

    // 1. Data EEPROM kilidini aç (Mass keys: 0xAE ardından 0x56)
    FLASH_DUKR = 0xAE;
    FLASH_DUKR = 0x56;
    uint16_t timeout = EEPROM_TIMEOUT;
    while (!(FLASH_IAPSR & (1 << 3))) {
        if (--timeout == 0) return 0;
    }

    // 2. EOP bayrağını temizle, veriyi yaz ve tamamlanmasını bekle
    FLASH_IAPSR &= ~(1 << 2);
    EEPROM_BASE[offset] = data;
    timeout = EEPROM_TIMEOUT;
    while (!(FLASH_IAPSR & (1 << 2))) {
        if (--timeout == 0) {
            FLASH_IAPSR &= ~(1 << 3);
            return 0;
        }
    }

    // 3. Güvenlik için kilidi tekrar kapat (DUL bitini sıfırla)
    FLASH_IAPSR &= ~(1 << 3);
    return EEPROM_BASE[offset] == data;
}

uint8_t eeprom_save_state(uint16_t freq, uint8_t vol) {
    if (!eeprom_write_byte(0, EEPROM_MAGIC)) return 0;
    if (!eeprom_write_byte(1, (uint8_t)(freq >> 8))) return 0;
    if (!eeprom_write_byte(2, (uint8_t)(freq & 0xFF))) return 0;
    if (!eeprom_write_byte(3, vol)) return 0;
    return 1;
}

// Kayıtlı geçerli veri varsa okur ve 1 döner, ilk açılışsa 0 döner
uint8_t eeprom_load_state(uint16_t *freq_out, uint8_t *vol_out) {
    if (EEPROM_BASE[0] != EEPROM_MAGIC) return 0;

    uint16_t f = ((uint16_t)EEPROM_BASE[1] << 8) | EEPROM_BASE[2];
    uint8_t  v = EEPROM_BASE[3];

    // Sınır kontrolü (Bozuk veri koruması)
    if (f < 870 || f > 1080) return 0;
    if (v > 15) v = 8;

    if (freq_out) *freq_out = f;
    if (vol_out)  *vol_out  = v;
    return 1;
}
