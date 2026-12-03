#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>

uint8_t eeprom_save_state(uint16_t freq, uint8_t vol);
uint8_t eeprom_load_state(uint16_t *freq_out, uint8_t *vol_out);

#endif
