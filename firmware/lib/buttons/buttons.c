#include "buttons.h"

// STM8S103F3 Saat, Port C ve ADC1 Donanım Yazmaçları
#define CLK_PCKENR2 (*(volatile uint8_t *)0x50CA)

#define PC_DDR      (*(volatile uint8_t *)0x500C)
#define PC_CR1      (*(volatile uint8_t *)0x500D)
#define PC_CR2      (*(volatile uint8_t *)0x500E)

#define ADC_CSR     (*(volatile uint8_t *)0x5400)
#define ADC_CR1     (*(volatile uint8_t *)0x5401)
#define ADC_CR2     (*(volatile uint8_t *)0x5402)
#define ADC_DRH     (*(volatile uint8_t *)0x5404)
#define ADC_DRL     (*(volatile uint8_t *)0x5405)
#define ADC_TDRL    (*(volatile uint8_t *)0x5407)

#define RAW_NONE      0
#define RAW_POWER     1
#define RAW_VOL_DOWN  2
#define RAW_VOL_UP    3
#define RAW_FREQ_DOWN 4
#define RAW_FREQ_UP   5
#define RAW_FUNC      6

#define ADC_CSR     (*(volatile uint8_t *)0x5400)
#define ADC_CR1     (*(volatile uint8_t *)0x5401)
#define ADC_CR2     (*(volatile uint8_t *)0x5402)
#define ADC_CR3     (*(volatile uint8_t *)0x5403)
#define ADC_DRH     (*(volatile uint8_t *)0x5404)
#define ADC_DRL     (*(volatile uint8_t *)0x5405)
#define ADC_TDRH    (*(volatile uint8_t *)0x5406)
#define ADC_TDRL    (*(volatile uint8_t *)0x5407)
/*
void buttons_init(void) {
    // 1. PC4 pinini saf analog giriş yap (Pull-up ve kesme kapalı)
    PC_DDR &= ~(1 << 4);
    PC_CR1 &= ~(1 << 4);
    PC_CR2 &= ~(1 << 4);
    ADC_TDRL = (1 << 2);     // AIN2 (PC4) dijital Schmitt Trigger kapat

    // 2. ADC1 Saatini aktif et
    CLK_PCKENR2 |= (1 << 3); // ADC1 saat biti (Bit 3)

    // 3. ADC1 Başlatma:
    // SPSEL = 100 (fMASTER/8 = 2 MHz), ADON = 1 (ADC'yi uyku modundan çıkar)
    ADC_CSR = 0x02;          // Kanal 2 (AIN2 / PC4)
    ADC_CR2 = 0x08;          // ALIGN = 1 (Sağa hizalı 10-bit)
    ADC_CR1 = 0x41;          // İlk yazma ADC'yi uyandırır (çevrim başlatmaz)

    for (volatile uint16_t i = 0; i < 1000; i++);
}
    */
/*
uint16_t buttons_read_adc(void) {
    ADC_CSR = 0x02;          // EOC bayrağını temizle (0) ve Kanal 2'yi (AIN2) seçili tut
    ADC_CR1 = 0x41;          // DİKKAT: |= (BSET) yerine tam byte yazma (=) ile çevrimi tetikle!

    uint16_t timeout = 5000;
    while (!(ADC_CSR & 0x80)) { // EOC (Bit 7) = 1 olana kadar bekle
        if (--timeout == 0) return 9999; // Timeout olursa ekranda 9999 görünür (teşhis kolaylığı)
    }

    // Sağa hizalı modda (ALIGN=1) önce DRL, sonra DRH okunmalıdır!
    uint8_t low  = ADC_DRL;
    uint8_t high = ADC_DRH;
    return ((uint16_t)(high & 0x03) << 8) | low;
}
*/
/*
uint16_t buttons_read_adc(void) {
    uint16_t sum = 0;

    for (uint8_t s = 0; s < 4; s++) {
        ADC_CSR = 0x02;          // AIN2 (PC4) seçili, EOC = 0
        ADC_CR1 = 0x41;          // Çevrimi başlat (fMASTER/8, ADON=1)

        uint16_t timeout = 5000;
        while (!(ADC_CSR & 0x80)) {
            if (--timeout == 0) return 9999;
        }

        // SDCC'nin okuma sırasını değiştirmesini kesin engellemek için volatile ara değişkenler:
        volatile uint8_t low  = ADC_DRL;
        volatile uint8_t high = ADC_DRH;
        sum += ((uint16_t)(high & 0x03) << 8) | low;
    }

    return sum >> 2; // 4 ölçümün ortalaması
}
    */






void buttons_init(void) {
    /*
    // PC4 pinini giriş yap (Pull-up ve kesme kapalı)
    PC_DDR &= ~(1 << 4);
    PC_CR1 &= ~(1 << 4);
    PC_CR2 &= ~(1 << 4);

    CLK_PCKENR2 |= (1 << 3); // ADC1 saatini aç

    ADC_CR3  = 0x00;         // Veri tamponunu (DBUF) kesin olarak kapat
    ADC_TDRH = 0x00;
    ADC_TDRL = (1 << 2);     // AIN2 (PC4) dijital giriş tamponunu kapat
    ADC_CSR  = 0x02;         // Kanal 2 (AIN2 = PC4)
    ADC_CR2  = 0x08;         // ALIGN = 1 (Sağa hizalı 10-bit)
    ADC_CR1  = 0x41;         // fMASTER/8 (2 MHz) ve ADON = 1 (ADC uyandır)

    for (volatile uint16_t i = 0; i < 2000; i++);
    */
   // 1. PC4 pinini saf analog giriş yap (Pull-up ve kesme kapalı)
    PC_DDR &= ~(1 << 4);
    PC_CR1 &= ~(1 << 4);
    PC_CR2 &= ~(1 << 4);

    CLK_PCKENR2 |= (1 << 3); // ADC1 saatini aç

    ADC_CR3  = 0x00;         // Veri tamponunu kapat
    ADC_TDRH = 0x00;
    ADC_TDRL = (1 << 2);     // AIN2 (PC4) dijital Schmitt Trigger kapat
    ADC_CSR  = 0x02;         // Kanal 2 (AIN2 = PC4)
    ADC_CR2  = 0x00;         // DİKKAT: ALIGN = 0 (Sola hizalı mod - /64 ile uyumlu!)
    ADC_CR1  = 0x41;         // fMASTER/8 (2 MHz) ve ADON = 1 (ADC uyandır)

    for (volatile uint16_t i = 0; i < 2000; i++);   
}
/*
uint16_t buttons_read_adc(void) {
    uint8_t low, high;

    ADC_CSR = 0x02;          // EOC temizle ve Kanal 2 (AIN2) seç
    ADC_CR1 = 0x41;          // Çevrimi başlat

    uint16_t timeout = 5000;
    while (!(ADC_CSR & 0x80)) {
        if (--timeout == 0) return 9999;
    }

    // Sağa hizalı modda önce DRL, sonra DRH okunur
    low  = ADC_DRL;
    high = ADC_DRH;

    //return ((uint16_t)high << 8) | low;
    //return ((uint16_t)(high & 0x03) << 8) | low;
    // 2. SDCC'de bit kaydırma (<< 8) hatasını önlemek için doğrudan yüksek byte ataması yap:
    uint16_t result = 0;
//    result = (high & 0x03);
//    result = (result * 256) + low; // SDCC bunu doğrudan üst byte'a (XH) yazar, kaydırma hatası yapmaz!
    result= ((uint16_t)high << 8) | low;
    result >>= 6;//result=result/64; 
    return result;    
}
*/
uint16_t buttons_read_adc(void) {
    uint8_t high, low;
    uint16_t result;

    ADC_CSR = 0x02;          // EOC temizle ve Kanal 2 (AIN2) seç
    ADC_CR1 = 0x41;          // Çevrimi başlat

    uint16_t timeout = 5000;
    while (!(ADC_CSR & 0x80)) {
        if (--timeout == 0) return 1023;
    }

    // Sola hizalı modda (ALIGN=0) önce DRH, sonra DRL okunur
    high = ADC_DRH;
    low  = ADC_DRL;

    result = ((uint16_t)high << 8) | low;
    result >>= 6; // / 64 ile 10-bit (0..1023) değere çevir

    return result;
}


static uint8_t decode_raw_button(void) {
    uint16_t adc = buttons_read_adc();

    if (adc >= 900) return RAW_NONE;
    if (adc <  210) return RAW_POWER;     // Ölçülen: 160
    if (adc <  290) return RAW_VOL_DOWN;  // Ölçülen: 260
    if (adc <  410) return RAW_VOL_UP;    // Ölçülen: 320
    if (adc <  575) return RAW_FREQ_DOWN; // Ölçülen: 500
    if (adc <  675) return RAW_FREQ_UP;   // Ölçülen: 650
    return RAW_FUNC;                      // Ölçülen: 700
}

// 30 ms döngü hızına göre kalibre edilmiştir (~60ms debounce, ~600ms uzun basış)
btn_event_t buttons_poll(void) {
    static uint8_t last_sample = RAW_NONE;
    static uint8_t stable_btn  = RAW_NONE;
    static uint16_t hold_ticks = 0;
    static uint8_t long_fired  = 0;

    uint8_t sample = decode_raw_button();

    // Gerilim bölücü geçiş anındaki ara değerleri elemek için 2 ardışık aynı okuma şartı
    if (sample != last_sample) {
        last_sample = sample;
        return BTN_NONE;
    }

    if (sample != RAW_NONE) {
        if (stable_btn == RAW_NONE) {
            stable_btn = sample;
            hold_ticks = 1;
            long_fired = 0;
        } else if (sample == stable_btn) {
            if (hold_ticks < 1000) hold_ticks++;

            // Uzun Basış (~600 ms)
            if (hold_ticks == 20 && !long_fired) {
                long_fired = 1;
                switch (stable_btn) {
                    case RAW_POWER:     return BTN_POWER_LONG;
                    case RAW_VOL_DOWN:  return BTN_VOL_DOWN_LONG;
                    case RAW_VOL_UP:    return BTN_VOL_UP_LONG;
                    case RAW_FREQ_DOWN: return BTN_FREQ_DOWN_LONG;
                    case RAW_FREQ_UP:   return BTN_FREQ_UP_LONG;
                    case RAW_FUNC:      return BTN_FUNC_LONG;
                }
            }
        }
    } else {
        // Tuş bırakıldı: Kısa basış kontrolü
        btn_event_t ev = BTN_NONE;
        if (stable_btn != RAW_NONE && !long_fired && hold_ticks >= 2) {
            switch (stable_btn) {
                case RAW_POWER:     ev = BTN_POWER_SHORT; break;
                case RAW_VOL_DOWN:  ev = BTN_VOL_DOWN_SHORT; break;
                case RAW_VOL_UP:    ev = BTN_VOL_UP_SHORT; break;
                case RAW_FREQ_DOWN: ev = BTN_FREQ_DOWN_SHORT; break;
                case RAW_FREQ_UP:   ev = BTN_FREQ_UP_SHORT; break;
                case RAW_FUNC:      ev = BTN_FUNC_SHORT; break;
            }
        }
        stable_btn = RAW_NONE;
        hold_ticks = 0;
        long_fired = 0;
        return ev;
    }
    return BTN_NONE;
}
