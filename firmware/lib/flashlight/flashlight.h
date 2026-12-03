#ifndef FLASHLIGHT_H
#define FLASHLIGHT_H

#include <stdint.h>

// 9 Farklı Aydınlatma ve Acil Durum Modu
typedef enum {
    LED_MODE_OFF = 0,       // 0: Tüm LED'ler kapalı
    LED_MODE_1_20,          // 1: LED1 %20 parlaklık
    LED_MODE_1_50,          // 2: LED1 %50 parlaklık
    LED_MODE_1_90,          // 3: LED1 %90 parlaklık
    LED_MODE_2_90,          // 4: LED2 %90 parlaklık
    LED_MODE_3_90,          // 5: LED3 %90 parlaklık
    LED_MODE_1_SOS,         // 6: LED1 ile SOS sinyali (... --- ...)
    LED_MODE_1_BLINK_FAST,  // 7: LED1 ile hızlı yanıp sönme
    LED_MODE_1_BLINK_SLOW,  // 8: LED1 ile yavaş yanıp sönme
    LED_MODE_COUNT          // Toplam mod sayısı (9)
} led_mode_t;

void flashlight_init(void);
void flashlight_set_mode(led_mode_t mode);
led_mode_t flashlight_get_mode(void);
const char* flashlight_get_mode_name(void); // OLED ekranda göstermek için kısa etiket
void flashlight_update(void);               // Ana döngüde her ~30ms'de bir çağrılır

#endif
