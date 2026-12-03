#include "flashlight.h"

// STM8S103F3 Saat, GPIO (Port A & D) ve TIM2 Yazmaçları
#define CLK_PCKENR1 (*(volatile uint8_t *)0x50C7)

#define PA_ODR      (*(volatile uint8_t *)0x5000)
#define PA_DDR      (*(volatile uint8_t *)0x5002)
#define PA_CR1      (*(volatile uint8_t *)0x5003)

#define PD_ODR      (*(volatile uint8_t *)0x500F)
#define PD_DDR      (*(volatile uint8_t *)0x5011)
#define PD_CR1      (*(volatile uint8_t *)0x5012)

// STM8S103F3P6 DOĞRU TIM2 Yazmaç Adresleri (RM0016)
#define TIM2_CR1    (*(volatile uint8_t *)0x5300)
#define TIM2_EGR    (*(volatile uint8_t *)0x5306)
#define TIM2_CCMR1  (*(volatile uint8_t *)0x5307)
#define TIM2_CCMR2  (*(volatile uint8_t *)0x5308)
#define TIM2_CCMR3  (*(volatile uint8_t *)0x5309)
#define TIM2_CCER1  (*(volatile uint8_t *)0x530A)
#define TIM2_CCER2  (*(volatile uint8_t *)0x530B)
#define TIM2_PSCR   (*(volatile uint8_t *)0x530E)
#define TIM2_ARRH   (*(volatile uint8_t *)0x530F)
#define TIM2_ARRL   (*(volatile uint8_t *)0x5310)
#define TIM2_CCR1H  (*(volatile uint8_t *)0x5311)
#define TIM2_CCR1L  (*(volatile uint8_t *)0x5312)
#define TIM2_CCR2H  (*(volatile uint8_t *)0x5313)
#define TIM2_CCR2L  (*(volatile uint8_t *)0x5314)
#define TIM2_CCR3H  (*(volatile uint8_t *)0x5315)
#define TIM2_CCR3L  (*(volatile uint8_t *)0x5316)

static led_mode_t current_mode = LED_MODE_OFF;
static uint8_t anim_step = 0;
static uint8_t anim_tick = 0;

// SOS Deseni (30 ms tick birimi cinsinden süreler: 1 birim = ~150 ms = 5 tick)
// 18 adımlık tam SOS çevrimi: S (. . .) + O (- - -) + S (. . .) + Uzun Bekleme
// Tek indeksler: LED AÇIK süresi, Çift indeksler: LED KAPALI süresi
static const uint8_t sos_timing[18] = {
    5, 5, 5, 5, 5, 12,     // S: 3 kısa yanış (150ms) + harf arası boşluk (360ms)
    15, 5, 15, 5, 15, 12,  // O: 3 uzun yanış (450ms) + harf arası boşluk (360ms)
    5, 5, 5, 5, 5, 35      // S: 3 kısa yanış (150ms) + kelime sonu bekleme (~1 sn)
};

// Donanımsal PWM Görev Döngülerini Ayarlar (0..100 arası yüzde)
static void set_pwm_duties(uint8_t d1, uint8_t d2, uint8_t d3) {
    // ARR = 999 olduğu için yüzde * 10 doğrudan CCR değerini verir (0..1000)
    uint16_t c1 = (uint16_t)d1 * 10;
    uint16_t c2 = (uint16_t)d2 * 10;
    uint16_t c3 = (uint16_t)d3 * 10;

    TIM2_CCR1H = (uint8_t)(c1 >> 8);
    TIM2_CCR1L = (uint8_t)(c1 & 0xFF);

    TIM2_CCR2H = (uint8_t)(c2 >> 8);
    TIM2_CCR2L = (uint8_t)(c2 & 0xFF);

    TIM2_CCR3H = (uint8_t)(c3 >> 8);
    TIM2_CCR3L = (uint8_t)(c3 & 0xFF);
}

void flashlight_init(void) {
    // 1. Pinleri Push-Pull Çıkış yap ve başlangıçta LOW (0) tut (MOSFET/Transistör kapalı)
    PD_ODR &= ~((1 << 4) | (1 << 3));
    PD_DDR |=  ((1 << 4) | (1 << 3)); // PD4 (LED1), PD3 (LED2) Output
    PD_CR1 |=  ((1 << 4) | (1 << 3)); // Push-Pull

    PA_ODR &= ~(1 << 3);
    PA_DDR |=  (1 << 3);              // PA3 (LED3) Output
    PA_CR1 |=  (1 << 3);              // Push-Pull

    // 2. TIM2 Saatini Aktif Et (CLK_PCKENR1 Bit 5 = TIM2)
    CLK_PCKENR1 |= (1 << 5);

    // 3. PWM Frekansı Ayarı: 16 MHz / 16 (PSCR=4) = 1 MHz -> ARR = 999 -> 1 kHz PWM
    // (1 kHz PWM frekansı hem göz kırpmasını önler hem MOSFET anahtarlama kaybını düşük tutar)
    TIM2_PSCR = 0x04;   // Bölücü: 2^4 = 16
    TIM2_ARRH = 0x03;   // 999 = 0x03E7
    TIM2_ARRL = 0xE7;

    // 4. Kanal 1 (PD4), Kanal 2 (PD3), Kanal 3 (PA3) -> PWM Mod 1 (OCxM = 110) + Preload Aktif
    TIM2_CCMR1 = 0x68;
    TIM2_CCMR2 = 0x68;
    TIM2_CCMR3 = 0x68;

    // 5. Tüm 3 kanalı aktif polarite HIGH olarak çıkışa bağla
    TIM2_CCER1 = 0x11;  // CC1E = 1, CC2E = 1
    TIM2_CCER2 = 0x01;  // CC3E = 1

    //set_pwm_duties(0, 0, 0);
    //TIM2_CR1 = 0x81;    // ARPE = 1 (Auto-reload preload), CEN = 1 (Sayıcıyı başlat)

    set_pwm_duties(0, 0, 0);
    TIM2_EGR = 0x01;    // UG (Update Generation): ARR ve PSC değerlerini anında yazmaçlara yükle
    TIM2_CR1 = 0x81;    // ARPE = 1, CEN = 1 (TIM2 sayıcısını başlat)    
}

void flashlight_set_mode(led_mode_t mode) {
    if (mode >= LED_MODE_COUNT) mode = LED_MODE_OFF;
    current_mode = mode;
    anim_step = 0;
    anim_tick = 0;

    switch (current_mode) {
        case LED_MODE_OFF:
            set_pwm_duties(0, 0, 0);
            break;
        case LED_MODE_1_20:
            set_pwm_duties(20, 0, 0);
            break;
        case LED_MODE_1_50:
            set_pwm_duties(50, 0, 0);
            break;
        case LED_MODE_1_90:
            set_pwm_duties(90, 0, 0);
            break;
        case LED_MODE_2_90:
            set_pwm_duties(0, 90, 0);
            break;
        case LED_MODE_3_90:
            set_pwm_duties(0, 0, 90);
            break;
        case LED_MODE_1_SOS:
        case LED_MODE_1_BLINK_FAST:
        case LED_MODE_1_BLINK_SLOW:
            set_pwm_duties(90, 0, 0); // Animasyon başlangıcında LED1 %90 ile yanar
            break;
        default:
            set_pwm_duties(0, 0, 0);
            break;
    }
}

led_mode_t flashlight_get_mode(void) {
    return current_mode;
}

const char* flashlight_get_mode_name(void) {
    switch (current_mode) {
        case LED_MODE_OFF:          return "LED:KAPALI";
        case LED_MODE_1_20:         return "LED1: %20 ";
        case LED_MODE_1_50:         return "LED1: %50 ";
        case LED_MODE_1_90:         return "LED1: %90 ";
        case LED_MODE_2_90:         return "LED2: %90 ";
        case LED_MODE_3_90:         return "LED3: %90 ";
        case LED_MODE_1_SOS:        return "LED1: SOS ";
        case LED_MODE_1_BLINK_FAST: return "LED1:HIZLI";
        case LED_MODE_1_BLINK_SLOW: return "LED1:YAVAS";
        default:                    return "";
    }
}

// Ana döngüde her 30 ms'de bir çağrılır (Sadece animasyon modlarında işlem yapar)
void flashlight_update(void) {
    if (current_mode == LED_MODE_1_SOS) {
        anim_tick++;
        if (anim_tick >= sos_timing[anim_step]) {
            anim_tick = 0;
            anim_step++;
            if (anim_step >= 18) anim_step = 0;
            // Çift adımlar (0, 2, 4...) LED AÇIK (%90), tek adımlar (1, 3, 5...) LED KAPALI
            set_pwm_duties((anim_step & 1) == 0 ? 90 : 0, 0, 0);
        }
    } 
    else if (current_mode == LED_MODE_1_BLINK_FAST) {
        // ~150 ms açık / ~150 ms kapalı (5 * 30ms)
        anim_tick++;
        if (anim_tick >= 5) {
            anim_tick = 0;
            anim_step = !anim_step;
            set_pwm_duties(anim_step ? 0 : 90, 0, 0);
        }
    } 
    else if (current_mode == LED_MODE_1_BLINK_SLOW) {
        // ~600 ms açık / ~600 ms kapalı (20 * 30ms)
        anim_tick++;
        if (anim_tick >= 20) {
            anim_tick = 0;
            anim_step = !anim_step;
            set_pwm_duties(anim_step ? 0 : 90, 0, 0);
        }
    }
}
