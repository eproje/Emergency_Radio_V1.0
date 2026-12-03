#ifndef POWER_MGR_H
#define POWER_MGR_H

#include <stdint.h>

void power_mgr_init(void);
void power_sleep_250ms(void);
void awu_isr(void) __interrupt(1); // SDCC'nin vektör tablosuna IRQ1'i eklemesi için şart

#endif
