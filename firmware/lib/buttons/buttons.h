#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

typedef enum {
    BTN_NONE = 0,
    BTN_POWER_SHORT,
    BTN_POWER_LONG,
    BTN_VOL_DOWN_SHORT,
    BTN_VOL_DOWN_LONG,
    BTN_VOL_UP_SHORT,
    BTN_VOL_UP_LONG,
    BTN_FREQ_DOWN_SHORT,
    BTN_FREQ_DOWN_LONG,
    BTN_FREQ_UP_SHORT,
    BTN_FREQ_UP_LONG,
    BTN_FUNC_SHORT,
    BTN_FUNC_LONG
} btn_event_t;

void buttons_init(void);
uint16_t buttons_read_adc(void); // Kalibrasyon/debug gerekirse ham ADC değeri döndürür
btn_event_t buttons_poll(void);  // Ana döngüde her ~30ms'de bir çağrılır

#endif
