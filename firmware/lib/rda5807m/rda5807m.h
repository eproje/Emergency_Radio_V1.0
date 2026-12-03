#ifndef RDA5807M_H
#define RDA5807M_H

#include <stdint.h>

#define RDA_ADDR_SEQ   0x10
#define RDA_ADDR_INDEX 0x11

void rda_set_power(uint8_t on);
void rda_init(void);
void rda_set_freq(uint16_t freq_100khz);
void rda_set_volume(uint8_t vol);
void rda_set_mute(uint8_t mute);
void rda_seek(uint8_t dir_up);
uint16_t rda_get_status(uint8_t *rssi, uint8_t *stereo, uint8_t *stc);


// RDS Fonksiyonları
void rda_rds_reset(void);
//uint8_t rda_rds_poll(char *ps_name_out); // ps_name_out en az 9 byte (8 char + '\0') olmalı
uint8_t rda_rds_poll(char *ps_name_out, uint16_t *freq_out, uint8_t *rssi_out, uint8_t *stereo_out);

#endif
