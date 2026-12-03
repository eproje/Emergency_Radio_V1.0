#ifndef BATTERY_H
#define BATTERY_H

#include <stdint.h>

void battery_init(void);
uint8_t battery_read_mv(uint16_t *mv_out); // Başarılıysa 1, ölçüm zaman aşımında 0 döndürür
uint8_t battery_get_percent(void);  // 0..100 arası doluluk yüzdesi döndürür

#endif
