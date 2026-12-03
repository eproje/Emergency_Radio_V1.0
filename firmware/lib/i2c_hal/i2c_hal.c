#include "i2c_hal.h"

#define CLK_CKDIVR  (*(volatile uint8_t *)0x50C6)
#define CLK_PCKENR1 (*(volatile uint8_t *)0x50C7)

void delay_ms(uint16_t ms) {
    for (uint16_t i = 0; i < ms; i++) {
        for (volatile uint16_t j = 0; j < 2600; j++);
    }
}

void i2c_init(void) {
    CLK_CKDIVR = 0x00;        // HSI = 16 MHz
    CLK_PCKENR1 |= (1 << 0);  // I2C saatini aktif et

    I2C_CR1 &= ~(1 << 0);     // PE = 0
    I2C_FREQR = 16;           // 16 MHz

#if USE_I2C_FAST_MODE
    I2C_CCRL = 13;            // 400 kHz Fast Mode
    I2C_CCRH = 0x80;
    I2C_TRISER = 6;
#else
    I2C_CCRL = 80;            // 100 kHz Standard Mode
    I2C_CCRH = 0x00;
    I2C_TRISER = 17;
#endif

    I2C_CR1 |= (1 << 0);      // PE = 1
}

void i2c_recover(void) {
    I2C_CR2 |= (1 << 7);  // SWRST = 1
    I2C_CR2 &= ~(1 << 7); // SWRST = 0
    i2c_init();
}

uint8_t i2c_start(uint8_t addr) {
    uint16_t timeout = I2C_TIMEOUT;
    I2C_CR2 |= (1 << 0);
    while (!(I2C_SR1 & (1 << 0))) {
        if (--timeout == 0) { i2c_recover(); return 0; }
    }
    (void)I2C_SR1;

    I2C_DR = (addr << 1);
    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 1))) {
        if (--timeout == 0) { i2c_recover(); return 0; }
    }
    (void)I2C_SR1;
    (void)I2C_SR3;
    return 1;
}

uint8_t i2c_write(uint8_t data) {
    uint16_t timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 7))) {
        if (--timeout == 0) { i2c_recover(); return 0; }
    }
    I2C_DR = data;

    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 2))) {
        if (--timeout == 0) { i2c_recover(); return 0; }
    }
    return 1;
}

void i2c_stop(void) {
    uint16_t timeout = I2C_TIMEOUT;
    I2C_CR2 |= (1 << 1);
    while (I2C_SR3 & (1 << 1)) {
        if (--timeout == 0) { i2c_recover(); break; }
    }
}
