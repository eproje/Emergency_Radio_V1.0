#include "power_mgr.h"

// STM8S103F3 Saat, AWU ve Çevresel Birim Yazmaçları (RM0016)
#define CLK_ICKR    (*(volatile uint8_t *)0x50C0)
#define CLK_PCKENR1 (*(volatile uint8_t *)0x50C7)
#define CLK_PCKENR2 (*(volatile uint8_t *)0x50CA)

#define ADC_CR1     (*(volatile uint8_t *)0x5401)
#define TIM2_CR1    (*(volatile uint8_t *)0x5300)

#define AWU_CSR     (*(volatile uint8_t *)0x50F0)
#define AWU_APR     (*(volatile uint8_t *)0x50F1)
#define AWU_TBR     (*(volatile uint8_t *)0x50F2)

// SDCC için AWU Kesme Vektörü (IRQ 1: Auto Wake-Up)
// Uyku sonrası işlemcinin kesme bayrağını temizleyip kaldığı yerden devam etmesini sağlar
void awu_isr(void) __interrupt(1) {
    (void)AWU_CSR; // AWU_CSR okunduğunda AWUF (uyandırma bayrağı) donanımsal olarak temizlenir
}

void power_mgr_init(void) {
    // 1. 128 kHz Düşük Hızlı Dahili Osilatörü (LSI) aç ve kararlı olmasını bekle
    CLK_ICKR |= (1 << 3); // LSIEN = 1
    while (!(CLK_ICKR & (1 << 4))); // LSIRDY = 1 bekle

    // 2. AWU Zamanlayıcı Ayarı (~250 ms uyku süresi için)
    // f_LSI = 128 kHz -> APR = 61 (Bölücü = 62 -> ~2.06 kHz), TBR = 0x0A (2^9 = 512) -> 512 / 2064 ≈ 248 ms
    AWU_CSR = 0x00;
    AWU_APR = 61;
    AWU_TBR = 0x0A;

    // 3. Genel kesmeleri aktif et (AWU kesmesinin işlemciyi HALT modundan uyandırabilmesi için şarttır)
    __asm__("rim");
}

void power_sleep_250ms(void) {
    // 1. Uyku öncesi yüksek akım çeken dahili blokları (ADC ve TIM2) durdur
    ADC_CR1  = 0x00;          // ADC tamamen kapalı (ADON = 0)
    TIM2_CR1 = 0x00;          // TIM2 sayıcısı durduruldu

    // 2. Çevresel birim saatlerini kapat (Sadece AWU saati açık kalır)
    uint8_t saved_pcken1 = CLK_PCKENR1;
    uint8_t saved_pcken2 = CLK_PCKENR2;
    CLK_PCKENR1 = 0x00;
    CLK_PCKENR2 = (1 << 2);   // Bit 2 = AWU saatini aktif tut, ADC1 saatini kapat

    // 3. AWU Uyandırma Kesmesini Aktif Et ve Active-Halt Moduna Gir
    (void)AWU_CSR;            // Olası eski bayrağı temizle
    AWU_CSR = (1 << 4);       // AWUEN = 1 (Auto Wake-Up aktif)

    __asm__("halt");          // İŞLEMCİ BURADA DERİN UYKUYA GEÇER (~15 uA)

    // --- ~250 ms SONRA AWU KESMESİYLE İŞLEMCİ BURADAN UYANIR ---
    AWU_CSR = 0x00;           // AWU'yu durdur

    // 4. Çevresel birim saatlerini ve ADC'yi geri yükle
    CLK_PCKENR1 = saved_pcken1;
    CLK_PCKENR2 = saved_pcken2;
    ADC_CR1     = 0x41;       // ADC'yi uyandır (fMASTER/8, ADON = 1)
    for (volatile uint8_t d = 0; d < 50; d++); // ADC uyanma stabilizasyonu (~30 us)
}
