#include "battery.h"

#define PD_DDR   (*(volatile uint8_t *)0x5011)
#define PD_CR1   (*(volatile uint8_t *)0x5012)
#define PD_CR2   (*(volatile uint8_t *)0x5013)

#define ADC_CSR  (*(volatile uint8_t *)0x5400)
#define ADC_CR1  (*(volatile uint8_t *)0x5401)
#define ADC_DRH  (*(volatile uint8_t *)0x5404)
#define ADC_DRL  (*(volatile uint8_t *)0x5405)
#define ADC_TDRL (*(volatile uint8_t *)0x5407)

void battery_init(void) {
    // PD2 (AIN3) pinini saf analog giriş yap
    PD_DDR   &= ~(1 << 2);
    PD_CR1   &= ~(1 << 2);
    PD_CR2   &= ~(1 << 2);
    ADC_TDRL |=  (1 << 3); // AIN3 dijital Schmitt Trigger kapat
}

uint8_t battery_read_mv(uint16_t *mv_out) {
    uint32_t sum = 0;

    if (!mv_out) return 0;

    // 4 ölçüm ortalaması (Sola hizalı ALIGN=0 modunda result >> 6 ile 10-bit okuma)
    for (uint8_t i = 0; i < 4; i++) {
        ADC_CSR = 0x03; // Kanal 3 (AIN3 / PD2) seç, EOC temizle
        ADC_CR1 = 0x41; // fMASTER/8 (2 MHz), çevrimi başlat

        uint16_t timeout = 5000;
        while (!(ADC_CSR & 0x80)) {
            if (--timeout == 0) return 0;
        }

        uint8_t high = ADC_DRH;
        uint8_t low  = ADC_DRL;
        uint16_t adc10 = (((uint16_t)high << 8) | low) >> 6;
        sum += adc10;
    }

    uint32_t avg_adc = sum >> 2;
    // 10k + 10k gerilim bölücü ve 3.3V VDD için: mV = (avg_adc * 825) / 128
    *mv_out = (uint16_t)((avg_adc * 825UL) >> 7);
    return 1;
}

uint8_t battery_get_percent(void) {
    uint16_t mv;
    if (!battery_read_mv(&mv)) return 0;

    if (mv >= 4150) return 100; // Tam şarj (4.15V üzeri)
    if (mv <= 3200) return 0;   // Boş / Kesme sınırı (3.20V altı)
    return (uint8_t)(((uint32_t)(mv - 3200) * 100UL) / 950UL);
}
