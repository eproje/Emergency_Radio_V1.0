#include <stdint.h>
#include "i2c_hal.h"
#include "ssd1306.h"
#include "rda5807m.h"
#include "buttons.h"
#include "flashlight.h"
#include "eeprom.h"
#include "battery.h"
#include "power_mgr.h"


// Pil Koruma Eşik Değerleri (mV)
#define BAT_CUTOFF_MV   3500  // LDO dropout noktasının üzerinde korumaya geçer
#define BAT_RECOVER_MV  3650  // Histerezis için daha yüksek gerilimde korumadan çıkar

#define PC_ODR (*(volatile uint8_t *)0x500B)
#define PC_DDR (*(volatile uint8_t *)0x500C)
#define PC_CR1 (*(volatile uint8_t *)0x500D)
#define PC_CR2 (*(volatile uint8_t *)0x500E)
#define AMP_MUTE_PIN (1 << 3)

static void amp_mute_init(void) {
    PC_ODR |= AMP_MUTE_PIN;
    PC_DDR |= AMP_MUTE_PIN;
    PC_CR1 |= AMP_MUTE_PIN;
    PC_CR2 &= ~AMP_MUTE_PIN;
}

static void amp_set_mute(uint8_t mute) {
    if (mute) PC_ODR |= AMP_MUTE_PIN;
    else      PC_ODR &= ~AMP_MUTE_PIN;
}

static uint8_t rssi_to_bars(uint8_t rssi) {
    if (rssi > 45) return 5;
    if (rssi > 35) return 4;
    if (rssi > 25) return 3;
    if (rssi > 15) return 2;
    if (rssi > 8)  return 1;
    return 0;
}

void main(void) {
    // Radyo ve Sistem Değişkenleri
    uint16_t current_freq = 875;
    uint8_t volume        = 10;
    uint8_t muted         = 0;
    uint8_t power_on      = 1;
    uint8_t rssi          = 0;
    uint8_t stereo        = 0;
    uint8_t bat_percent   = 100;

    // RDS ve Arayüz Zamanlayıcıları
    char station_name[9]  = "        ";
    uint8_t rds_ready     = 0;
    uint8_t osd_timer     = 0;  // Geçici mesaj süresi (30ms biriminde)
    uint8_t save_timer    = 0;  // EEPROM gecikmeli kayıt sayacı
    uint8_t status_tick   = 10; // Üst satır ve durum yenileme sayacı
    uint8_t bat_tick      = 100;// Pil ölçüm sayacı (~3 saniyede bir ölçüm)
    uint8_t x;                  // C89 uyumlu genel koordinat değişkeni
    
    //bat_low_lock = 0; // 1 = Pil bitti, sistem korumada
    uint8_t bat_low_lock  = 0; // 1 = Pil bitti, sistem korumada
    uint8_t low_bat_count = 0; // Ardışık düşük voltaj sayacı (Yük dalgalanma filtresi)
    uint16_t bat_mv       = 3700;

    // 1. Tüm Çevresel Birimleri Başlat
    amp_mute_init();
    i2c_init();
    buttons_init();
    flashlight_init();
    battery_init();
    power_mgr_init();
    delay_ms(100);

    oled_init();
    oled_clear();

    // 2. EEPROM'dan Son Kayıtlı Frekans ve Ses Seviyesini Yükle
    if (!eeprom_load_state(&current_freq, &volume)) {
        current_freq = 875; // İlk açılış varsayılanı: 87.5 MHz
        volume = 10;
    }

    // 3. FM Radyoyu Başlat
    rda_init();
    rda_rds_reset();
    rda_set_volume(volume);
    rda_set_freq(current_freq);
    delay_ms(200);
    amp_set_mute(muted);

    bat_percent = battery_get_percent();

    while (1) {
        
        // ====================================================================
        // 0. PİL KORUMA KONTROLÜ (LOW VOLTAGE CUTOFF)
        // ====================================================================
        if (++bat_tick >= 35) { // Her ~1 saniyede bir batarya gerilimini denetle
            uint16_t measured_bat_mv;
            uint8_t measurement_ok;
            uint8_t enter_bat_lock = 0;

            bat_tick = 0;

            measurement_ok = battery_read_mv(&measured_bat_mv);
            if (measurement_ok) {
                bat_mv = measured_bat_mv;
                if (bat_mv >= 4150)      bat_percent = 100;
                else if (bat_mv <= 3200) bat_percent = 0;
                else                     bat_percent = (uint8_t)(((uint32_t)(bat_mv - 3200) * 100UL) / 950UL);
            } else {
                bat_percent = 0;
            }

            if (!bat_low_lock) {
                if (!measurement_ok || bat_mv <= BAT_CUTOFF_MV) {
                    if (++low_bat_count >= 3) enter_bat_lock = 1;
                } else {
                    low_bat_count = 0;
                }
            } else {
                // Korumadayken şarj edildi mi kontrol et (3.45V üzeri)
                if (measurement_ok && bat_mv >= BAT_RECOVER_MV) {
                    bat_low_lock = 0;
                    oled_display_on(1);
                    oled_clear();
                    if (power_on) {
                        rda_set_power(1);
                        rda_set_volume(volume);
                        rda_set_freq(current_freq);
                        rda_set_mute(muted);
                        amp_set_mute(muted);
                        rda_rds_reset();
                        rds_ready = 0;
                        status_tick = 10;
                    }
                }
            }

            if (enter_bat_lock) {
                uint8_t save_failed = 0;
                bat_low_lock = 1;
                low_bat_count = 0;

                // Bekleyen EEPROM kaydı varsa güvende tut
                if (save_timer > 0) {
                    save_failed = !eeprom_save_state(current_freq, volume);
                    save_timer = 0;
                }

                // Tüm yükleri kapat ve kullanıcıya 1.5 sn uyarı göster
                flashlight_set_mode(LED_MODE_OFF);
                amp_set_mute(1);
                rda_set_power(0);
                oled_clear();
                if (save_failed) oled_print_str_2x(0, 0, "KAYIT HATA");
                oled_print_str_2x(24, 2, "PIL AZ");
                delay_ms(1500);
                oled_clear();
                oled_display_on(0); // OLED paneli tamamen uyut
            }
        }

        // Eğer sistem pil korumasındaysa normal işleyişi durdur, sadece tuş uyarısını yönet
        if (bat_low_lock) {

                uint16_t raw = buttons_read_adc();
                if (raw < 900) { // Herhangi bir butona basıldıysa
                    oled_display_on(1);
                    oled_clear();
                    oled_print_str_2x(24, 1, "PIL AZ");
                    delay_ms(1500);
                    oled_clear();
                    oled_display_on(0);
                }
                power_sleep_250ms(); // 250 ms derin uyku (~15 uA)
                // Uyandıktan sonra şarj kontrolü için bat_tick'i artır
                bat_tick += 8; // 8 * 30ms ≈ 240ms
                continue;
        }

        // 2. Radyo POWER tuşuyla kapatıldıysa VE El Feneri de kapalıysa:
        if (!power_on && flashlight_get_mode() == LED_MODE_OFF) {
            uint16_t raw = buttons_read_adc();
            // Sadece POWER (ADC < 210) veya FUNC (675..899) tuşuna basıldıysa uyandır
            if (raw < 210) {
                // POWER tuşuna basıldı -> Sistemi uyandır
                while (buttons_read_adc() < 900) delay_ms(20); // Tuşun bırakılmasını bekle
                power_on = 1;
                oled_display_on(1);
                oled_clear();
                rda_set_power(1);
                rda_set_volume(volume);
                rda_set_freq(current_freq);
                rda_set_mute(muted);
                amp_set_mute(muted);
                rda_rds_reset();
                rds_ready = 0;
                status_tick = 10;
            } 
            else if (raw >= 675 && raw < 900) {
                // Radyo kapalıyken FUNC tuşuna basıldı -> Sadece El Fenerini aç (Radyo kapalı kalır!)
                while (buttons_read_adc() < 900) delay_ms(20);
                flashlight_init(); // TIM2'yi yeniden başlat
                flashlight_set_mode(LED_MODE_1_20);
            } 
            else {
                power_sleep_250ms(); // Hiçbir tuşa basılmadıysa 250 ms derin uykuya devam et
            }
            continue;
        }

        // ====================================================================
        // 1. 6-BUTON ADC KONTROLÜ
        // ====================================================================
        btn_event_t ev = buttons_poll();
        switch (ev) {
            case BTN_POWER_SHORT:
            case BTN_POWER_LONG: {
                uint8_t save_failed = 0;
                power_on = !power_on;
                if (!power_on) {
                    // Radyoyu ve ekranı bekleme moduna al (El feneri bağımsız çalışabilir)
                    if (save_timer > 0) {
                        save_failed = !eeprom_save_state(current_freq, volume);
                        save_timer = 0;
                    }
                    amp_set_mute(1);
                    rda_set_power(0);
                    oled_clear();
                    oled_print_str_2x(0, 0, "RADYO");
                    oled_print_str_2x(0, 2, save_failed ? "KAYIT HATA" : "KAPALI");
                    delay_ms(700);
                    oled_clear();
                } else {
                    rda_set_power(1);
                    rda_set_volume(volume);
                    rda_set_freq(current_freq);
                    rda_set_mute(muted);
                    amp_set_mute(muted);
                    rda_rds_reset();
                    rds_ready = 0;
                    status_tick = 10;
                }
                break;
            }

            case BTN_FREQ_UP_SHORT:
            case BTN_FREQ_DOWN_SHORT: {
                if (!power_on) break;
                if (ev == BTN_FREQ_UP_SHORT) current_freq = (current_freq >= 1080) ? 870 : current_freq + 1;
                else                         current_freq = (current_freq <= 870)  ? 1080 : current_freq - 1;

                rda_rds_reset();
                rds_ready   = 0;
                osd_timer   = 0;
                save_timer  = 70; // ~2.1 saniye sonra EEPROM'a kaydet
                rda_set_freq(current_freq);
                status_tick = 10;
                break;
            }

            case BTN_FREQ_UP_LONG:
            case BTN_FREQ_DOWN_LONG: {
                if (!power_on) break;
                rda_rds_reset();
                rds_ready  = 0;
                osd_timer  = 0;
                save_timer = 70;

                x = oled_print_str_2x(0, 2, "ARANIYOR..");
                oled_clear_to_eol_2x(x, 2);

                rda_seek(ev == BTN_FREQ_UP_LONG ? 1 : 0);
                delay_ms(350);
                status_tick = 10;
                break;
            }

            case BTN_VOL_UP_SHORT:
            case BTN_VOL_DOWN_SHORT: {
                if (!power_on) break;
                muted = 0;
                rda_set_mute(0);
                if (ev == BTN_VOL_UP_SHORT && volume < 15) volume++;
                if (ev == BTN_VOL_DOWN_SHORT && volume > 0) volume--;
                rda_set_volume(volume);
                amp_set_mute(0);

                save_timer = 70;
                x = oled_print_str_2x(0, 2, "SES: ");
                x = oled_print_int_2x(x, 2, volume);
                oled_clear_to_eol_2x(x, 2);
                osd_timer = 50; // 1.5 saniye OSD mesajı
                break;
            }

            case BTN_VOL_DOWN_LONG: {
                if (!power_on) break;
                muted = !muted;
                rda_set_mute(muted);
                amp_set_mute(muted);
                x = oled_print_str_2x(0, 2, muted ? "SESSIZ" : "SES ACIK");
                oled_clear_to_eol_2x(x, 2);
                osd_timer = 50;
                break;
            }

            case BTN_FUNC_SHORT: {
                led_mode_t next = (led_mode_t)((flashlight_get_mode() + 1) % LED_MODE_COUNT);
                flashlight_set_mode(next);
                if (power_on) {
                    x = oled_print_str_2x(0, 2, flashlight_get_mode_name());
                    oled_clear_to_eol_2x(x, 2);
                    osd_timer = 50;
                }
                break;
            }

            case BTN_FUNC_LONG: {
                flashlight_set_mode(LED_MODE_OFF);
                if (power_on) {
                    x = oled_print_str_2x(0, 2, flashlight_get_mode_name());
                    oled_clear_to_eol_2x(x, 2);
                    osd_timer = 50;
                }
                break;
            }

            default:
                break;
        }

        // ====================================================================
        // 2. GECİKMELİ EEPROM KAYDI VE GEÇİCİ OSD ZAMANLAYICISI
        // ====================================================================
        if (save_timer > 0) {
            save_timer--;
            if (save_timer == 0) {
                if (!eeprom_save_state(current_freq, volume)) {
                    x = oled_print_str_2x(0, 2, "KAYIT HATA");
                    oled_clear_to_eol_2x(x, 2);
                    osd_timer = 50;
                }
            }
        }

        if (osd_timer > 0) {
            osd_timer--;
            if (osd_timer == 0 && power_on) {
                status_tick = 10; // OSD süresi bitti, normal ekrana dön
            }
        }


        // ====================================================================
        // 3. RADYO AÇIKSA RDS VE EKRAN GÜNCELLEMELERİ
        // ====================================================================
        if (power_on) {
            // 3A. RDS Paketlerini Yokla
            if (rda_rds_poll(station_name, &current_freq, &rssi, &stereo)) {
                rds_ready = 1;
                if (osd_timer == 0) {
                    x = oled_print_str_2x(0, 2, station_name); // Tüm alt satır RDS'e ayrıldı
                    oled_clear_to_eol_2x(x, 2);
                }
            }

            // 3B. Periyodik Ekran Yenileme (~300 ms)
            if (++status_tick >= 10) {
                status_tick = 0;

                // --- ÜST SATIR (Page 0-1): Frekans + Küçük MHz/ST + Sinyal + Pil ---
                // 1. Büyük Frekans (87.5 -> 48px, 104.5 -> 60px)
                x = oled_print_fixed_2x(0, 0, current_freq, 1);
                oled_clear_area_2x(x, 62, 0); // 4 basamaktan 5 basamağa geçişte kalan boşluğu temizle

                // 2. Orta Blok (62..80 px): Üstte küçük "MHz", altta küçük "ST" veya "MO"
                oled_print_str(62, 0, "MHz");
                oled_print_str(62, 1, stereo ? "ST " : "MO ");

                // 3. Sağ Blok (84..127 px): Sinyal Barı + Pil İkonu
                oled_draw_signal_2x(84, 0, rssi_to_bars(rssi));
                oled_draw_battery_2x(104, 0, bat_percent);

                // --- ALT SATIR (Page 2-3): RDS İstasyon Adı veya "---" ---
                if (osd_timer == 0) {
                    if (!rds_ready) {
                        x = oled_print_str_2x(0, 2, "---");
                        oled_clear_to_eol_2x(x, 2);
                    } else {
                        x = oled_print_str_2x(0, 2, station_name);
                        oled_clear_to_eol_2x(x, 2);
                    }
                }
            }
        }


        // ====================================================================
        // 4. EL FENERİ EFEKT GÜNCELLEMESİ VE DÖNGÜ BEKLEMESİ
        // ====================================================================
        flashlight_update();
        delay_ms(30);
    }
}
