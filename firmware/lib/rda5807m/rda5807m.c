#include "rda5807m.h"
#include "i2c_hal.h"

#define REG_02H 0
#define REG_03H 1
#define REG_04H 2
#define REG_05H 3
#define REG_06H 4
#define REG_07H 5

static uint16_t rda_regs[6] = {
    0xC00D, // 0x02: DHIZ=1, DMUTE=1, MONO=0, BASS=1, SEEKUP=1, CLK_MODE=000 (32.768kHz), ENABLE=1
    0x0000, // 0x03: Kanal / Frekans ayarı
    0x0400, // 0x04: DE=1 (50us Avrupa de-emphasis)
    0x888F, // 0x05: INT_MODE=1, SEEKTH=1000, LNA_PORT=10, VOLUME=15
    0x0000, // 0x06
    0x0000  // 0x07
};

static uint8_t rda_write_regs(uint8_t count) {
    if (count > 6) count = 6;
    if (!i2c_start(RDA_ADDR_SEQ)) return 0;

    for (uint8_t i = 0; i < count; i++) {
        if (!i2c_write((uint8_t)(rda_regs[i] >> 8)))   { i2c_stop(); return 0; }
        if (!i2c_write((uint8_t)(rda_regs[i] & 0xFF))) { i2c_stop(); return 0; }
    }
    i2c_stop();
    return 1;
}

static uint8_t rda_write_reg(uint8_t reg_addr, uint16_t val) {
    if (reg_addr >= 0x02 && reg_addr <= 0x07) {
        rda_regs[reg_addr - 0x02] = val;
    }

    if (!i2c_start(RDA_ADDR_INDEX)) return 0;
    if (!i2c_write(reg_addr))              { i2c_stop(); return 0; }
    if (!i2c_write((uint8_t)(val >> 8)))   { i2c_stop(); return 0; }
    if (!i2c_write((uint8_t)(val & 0xFF))) { i2c_stop(); return 0; }
    i2c_stop();
    return 1;
}

static uint16_t rda_read_reg(uint8_t reg_addr) {
    uint8_t hi = 0, lo = 0;
    uint16_t timeout;

    if (!i2c_start(RDA_ADDR_INDEX)) return 0;
    if (!i2c_write(reg_addr)) { i2c_stop(); return 0; }

    I2C_CR2 |= (1 << 0); // Repeated START
    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 0))) { if (--timeout == 0) { i2c_recover(); return 0; } }
    (void)I2C_SR1;

    I2C_DR = (RDA_ADDR_INDEX << 1) | 0x01;
    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 1))) { if (--timeout == 0) { i2c_recover(); return 0; } }

    I2C_CR2 |= (1 << 2);  // ACK = 1
    I2C_CR2 |= (1 << 3);  // POS = 1
    (void)I2C_SR1;
    (void)I2C_SR3;
    I2C_CR2 &= ~(1 << 2); // ACK = 0

    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 2))) { if (--timeout == 0) { i2c_recover(); return 0; } }
    I2C_CR2 |= (1 << 1);  // STOP
    hi = I2C_DR;
    lo = I2C_DR;

    I2C_CR2 &= ~(1 << 3); // POS = 0
    return ((uint16_t)hi << 8) | lo;
}

void rda_set_power(uint8_t on) {

    if (on) {
        rda_init(); // Sadece ENABLE=1 değil, RDS_EN ve tüm yazmaçları geri yükler!
    } else {
        rda_regs[REG_02H] &= ~(1 << 0); // ENABLE = 0 (Power-down)
        rda_write_reg(0x02, rda_regs[REG_02H]);
    }   
}
void rda_init(void) {
    rda_regs[REG_02H] = 0xC003; // Soft Reset + Enable
    rda_write_regs(1);
    delay_ms(50);

    rda_regs[REG_02H] = 0xC00D; // Normal çalışma (Bass + RDS + Enable)
    rda_write_regs(6);
}

void rda_set_freq(uint16_t freq_100khz) {
    if (freq_100khz < 870)  freq_100khz = 870;
    if (freq_100khz > 1080) freq_100khz = 1080;

    uint16_t chan = freq_100khz - 870;
    rda_regs[REG_03H] = (chan << 6) | (1 << 4);
    rda_write_regs(2);
    rda_regs[REG_03H] &= ~(1 << 4);
}

void rda_set_volume(uint8_t vol) {
    if (vol > 15) vol = 15;
    rda_regs[REG_05H] = (rda_regs[REG_05H] & 0xFFF0) | (vol & 0x0F);
    rda_write_reg(0x05, rda_regs[REG_05H]);
}

void rda_set_mute(uint8_t mute) {
    if (mute) rda_regs[REG_02H] &= ~(1 << 14);
    else      rda_regs[REG_02H] |=  (1 << 14);
    rda_write_reg(0x02, rda_regs[REG_02H]);
}

void rda_seek(uint8_t dir_up) {
    if (dir_up) rda_regs[REG_02H] |=  (1 << 9);
    else        rda_regs[REG_02H] &= ~(1 << 9);

    rda_regs[REG_02H] |= (1 << 8);
    rda_write_reg(0x02, rda_regs[REG_02H]);
    rda_regs[REG_02H] &= ~(1 << 8);
}

uint16_t rda_get_status(uint8_t *rssi, uint8_t *stereo, uint8_t *stc) {
    uint16_t reg0A = rda_read_reg(0x0A);
    uint16_t reg0B = rda_read_reg(0x0B);

    if (stc)    *stc    = (reg0A & (1 << 14)) ? 1 : 0;
    if (stereo) *stereo = (reg0A & (1 << 10)) ? 1 : 0;
    if (rssi)   *rssi   = (uint8_t)((reg0B >> 9) & 0x7F);

    return 870 + (reg0A & 0x03FF);
}


// RDS Tampon ve Doğrulama Değişkenleri
static char rds_ps[9]      = "        "; // Ekrana basılacak onaylanmış istasyon adı
static char rds_ps_cand[8];              // Aday tampon (Çift doğrulama için)
static uint8_t rds_mask    = 0;

void rda_rds_reset(void) {
    for (uint8_t i = 0; i < 8; i++) {
        rds_ps[i]      = ' ';
        rds_ps_cand[i] = 0; // Geçersiz başlangıç değeri
    }
    rds_ps[8] = '\0';
    rds_mask  = 0;
}

// 0x0A'dan 0x0F'ye kadar 6 yazmacı (12 byte) tek seferde okur (RM0016 N > 2 prosedürü)
static uint8_t rda_read_all_status(uint16_t *regs) {
    uint8_t total_bytes = 12;
    uint16_t timeout;

    I2C_CR2 |= (1 << 2); // ACK = 1
    I2C_CR2 |= (1 << 0); // START
    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 0))) { if (--timeout == 0) { i2c_recover(); return 0; } }
    (void)I2C_SR1;

    I2C_DR = (RDA_ADDR_SEQ << 1) | 0x01;
    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 1))) { if (--timeout == 0) { i2c_recover(); return 0; } }
    (void)I2C_SR1;
    (void)I2C_SR3;

    uint8_t idx = 0;
    while (total_bytes > 3) {
        timeout = I2C_TIMEOUT;
        while (!(I2C_SR1 & (1 << 6))) { if (--timeout == 0) { i2c_recover(); return 0; } }
        uint8_t b = I2C_DR;
        if ((idx & 1) == 0) regs[idx >> 1] = ((uint16_t)b << 8);
        else                regs[idx >> 1] |= b;
        idx++;
        total_bytes--;
    }

    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 2))) { if (--timeout == 0) { i2c_recover(); return 0; } }
    I2C_CR2 &= ~(1 << 2); // ACK = 0

    uint8_t b_n2 = I2C_DR;
    if ((idx & 1) == 0) regs[idx >> 1] = ((uint16_t)b_n2 << 8);
    else                regs[idx >> 1] |= b_n2;
    idx++;

    I2C_CR2 |= (1 << 1);  // STOP
    uint8_t b_n1 = I2C_DR;
    if ((idx & 1) == 0) regs[idx >> 1] = ((uint16_t)b_n1 << 8);
    else                regs[idx >> 1] |= b_n1;
    idx++;

    timeout = I2C_TIMEOUT;
    while (!(I2C_SR1 & (1 << 6))) { if (--timeout == 0) { i2c_recover(); return 0; } }
    uint8_t b_n = I2C_DR;
    if ((idx & 1) == 0) regs[idx >> 1] = ((uint16_t)b_n << 8);
    else                regs[idx >> 1] |= b_n;

    return 1;
}


// 3 Katmanlı Filtreli RDS Okuyucu
uint8_t rda_rds_poll(char *ps_name_out, uint16_t *freq_out, uint8_t *rssi_out, uint8_t *stereo_out) {
    uint16_t st[6]; // st[0]=0x0A, st[1]=0x0B, st[2]=BLOKA, st[3]=BLOKB, st[4]=BLOKC, st[5]=BLOKD
    if (!rda_read_all_status(st)) return 0;

    // 1. Durum bilgilerini güncelle
    if (freq_out)   *freq_out   = 870 + (st[0] & 0x03FF);
    if (stereo_out) *stereo_out = (st[0] & (1 << 10)) ? 1 : 0;
    if (rssi_out)   *rssi_out   = (uint8_t)((st[1] >> 9) & 0x7F);

    // 2. RDSR (Bit 15: Yeni grup hazır) VE RDSS (Bit 14: RDS senkronizasyonu kilitli) kontrolü
    if ((st[0] & 0xC000) != 0xC000) return 0;

    // 3. Katman: Sıkı Donanım Hata Kontrolü (BLERB ve BLERD)
    // 0x0B yazmacı: Bit[5:4] = BLERB, Bit[1:0] = BLERD
    uint8_t blerb = (st[1] >> 4) & 0x03;
    uint8_t blerd = st[1] & 0x03;
    
    // Sadece hatasız (0) veya en fazla 1-2 bit düzeltilmiş (1) paketleri kabul et
    if (blerb > 1 || blerd > 1) return 0;

    // Grup Tipi 0 (0A veya 0B) kontrolü
    uint8_t group_type = (st[3] >> 12) & 0x0F;
    if (group_type == 0) {
        uint8_t seg    = st[3] & 0x03;
        uint8_t offset = seg * 2;
        uint8_t c1     = (uint8_t)(st[5] >> 8);
        uint8_t c2     = (uint8_t)(st[5] & 0xFF);

        // 2. Katman: Sıkı Karakter Seti Filtresi
        // RDS PS Name neredeyse her zaman Büyük Harf (A-Z), Rakam (0-9), Boşluk ve temel noktalama içerir
        if (c1 < 32 || c1 > 122 || c2 < 32 || c2 > 122) return 0;

        // 3. Katman: Sıfır Hata (BLER=0) ise doğrudan kabul et; 1-2 bit düzeltmeli (BLER=1) ise 2 kez doğrula!
        uint8_t verified = 0;
        if (blerb == 0 && blerd == 0) {
            verified = 1; // Donanım paketi %100 hatasız çözdü, beklemeye gerek yok!
        } else if (rds_ps_cand[offset] == (char)c1 && rds_ps_cand[offset + 1] == (char)c2) {
            verified = 1; // Hata düzeltmeli paket arka arkaya 2 kez doğrulandı
        }

        rds_ps_cand[offset]     = (char)c1;
        rds_ps_cand[offset + 1] = (char)c2;

        if (verified) {
            if (rds_ps[offset] != (char)c1 || rds_ps[offset + 1] != (char)c2) {
                rds_ps[offset]     = (char)c1;
                rds_ps[offset + 1] = (char)c2;
                rds_ps[8]          = '\0';
                rds_mask |= (1 << seg);

                if (ps_name_out) {
                    for (uint8_t i = 0; i < 9; i++) ps_name_out[i] = rds_ps[i];
                }
                return 1;
            }
        }
    //
    }
    return 0;
}
