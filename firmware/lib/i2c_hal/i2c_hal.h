#ifndef I2C_HAL_H
#define I2C_HAL_H

#include <stdint.h>

// 1 = 400 kHz Fast Mode, 0 = 100 kHz Standard Mode
#define USE_I2C_FAST_MODE 1
#define I2C_TIMEOUT       2000

// Donanım Yazmaçları (Sadece I2C modülünün bilmesi gerekenler dışarıya kapalı tutulabilir)
#define I2C_CR1   (*(volatile uint8_t *)0x5210)
#define I2C_CR2   (*(volatile uint8_t *)0x5211)
#define I2C_FREQR (*(volatile uint8_t *)0x5212)
#define I2C_DR    (*(volatile uint8_t *)0x5216)
#define I2C_SR1   (*(volatile uint8_t *)0x5217)
#define I2C_SR2   (*(volatile uint8_t *)0x5218)
#define I2C_SR3   (*(volatile uint8_t *)0x5219)
#define I2C_CCRL  (*(volatile uint8_t *)0x521B)
#define I2C_CCRH  (*(volatile uint8_t *)0x521C)
#define I2C_TRISER (*(volatile uint8_t *)0x521D)

void delay_ms(uint16_t ms);
void i2c_init(void);
void i2c_recover(void);
uint8_t i2c_start(uint8_t addr);
uint8_t i2c_write(uint8_t data);
void i2c_stop(void);

#endif
