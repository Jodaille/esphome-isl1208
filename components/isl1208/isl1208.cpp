
#include "isl1208.h"
#include "esphome/core/log.h"

namespace esphome {
namespace isl1208 {

static const char *const TAG = "isl1208";

static const uint8_t REG_SECONDS = 0x00;
static const uint8_t REG_STATUS  = 0x07;

static const uint8_t WRTC = 0x10;
static const uint8_t RTCF = 0x01;

uint8_t ISL1208::bcd_to_dec(uint8_t val) {
  return ((val >> 4) * 10) + (val & 0x0F);
}

uint8_t ISL1208::dec_to_bcd(uint8_t val) {
  return ((val / 10) << 4) | (val % 10);
}

void ISL1208::setup() {
  ESP_LOGCONFIG(TAG, "Initialisation ISL1208");

  uint8_t status;

  if (!this->read_byte(REG_STATUS, &status)) {
    ESP_LOGE(TAG, "Impossible de lire le registre de statut");
    this->mark_failed();
    return;
  }

  if (status & RTCF) {
    ESP_LOGW(TAG, "RTCF actif : l'horloge a perdu sa validite");
  }

  ESP_LOGI(TAG, "ISL1208 detecte a l'adresse 0x6F");
}

void ISL1208::dump_config() {
  ESP_LOGCONFIG(TAG, "ISL1208 RTC");
  LOG_I2C_DEVICE(this);
  LOG_UPDATE_INTERVAL(this);
}

bool ISL1208::read_clock(ESPTime &now) {
  uint8_t data[7];

  if (!this->read_bytes(REG_SECONDS, data, 7)) {
    ESP_LOGE(TAG, "Erreur de lecture RTC");
    return false;
  }
  ESP_LOGI(TAG,
  "RTC RAW : SEC=%02X MIN=%02X HOUR=%02X "
  "DAY=%02X MONTH=%02X YEAR=%02X DOW=%02X",
  data[0], data[1], data[2],
  data[3], data[4], data[5], data[6]);

  now.second = bcd_to_dec(data[0] & 0x7F);
  now.minute = bcd_to_dec(data[1] & 0x7F);

    // Lecture du format 12h ou 24h
    if (data[2] & 0x80) {
    // Format 24 heures
    now.hour = bcd_to_dec(data[2] & 0x3F);
    } else {
    // Format 12 heures
    uint8_t hour12 = bcd_to_dec(data[2] & 0x1F);
    bool pm = (data[2] & 0x20) != 0;

    if (hour12 == 12)
        hour12 = 0;

    now.hour = hour12 + (pm ? 12 : 0);
    }

  now.hour = bcd_to_dec(data[2] & 0x3F);
  now.day_of_month = bcd_to_dec(data[3] & 0x3F);
  now.month = bcd_to_dec(data[4] & 0x1F);
  now.year = 2000 + bcd_to_dec(data[5] & 0xFF);

  // Le jour de la semaine est code sur 3 bits.
  now.day_of_week = (data[6] & 0x07) + 1;

    // Calcul du timestamp depuis le mois et le jour
    now.recalc_timestamp_utc(false);

    // Verification des champs
    if (now.year < 2019 ||
        now.month < 1 || now.month > 12 ||
        now.day_of_month < 1 || now.day_of_month > 31 ||
        now.hour > 23 ||
        now.minute > 59 ||
        now.second > 59) {

    ESP_LOGE(TAG, "Date/heure RTC invalide");
    return false;
    }

    return true;
}

void ISL1208::update() {
  ESPTime now;

  if (!read_clock(now)) {
    ESP_LOGW(TAG, "Lecture de l'heure impossible");
    return;
  }

  char time_buffer[16];
  char date_buffer[16];

  snprintf(time_buffer, sizeof(time_buffer),
           "%02u:%02u:%02u",
           now.hour, now.minute, now.second);

  snprintf(date_buffer, sizeof(date_buffer),
           "%02u/%02u/%04u",
           now.day_of_month, now.month, now.year);

  if (time_sensor_ != nullptr) {
    time_sensor_->publish_state(time_buffer);
  }

  if (date_sensor_ != nullptr) {
    date_sensor_->publish_state(date_buffer);
  }

  ESP_LOGD(TAG, "Heure RTC : %s %s",
           date_buffer, time_buffer);
}



    bool ISL1208::write_time(ESPTime now) {
    if (!now.is_valid()) {
        ESP_LOGE(TAG, "Heure invalide");
        return false;
    }

    uint8_t status;

    if (!this->read_byte(0x07, &status)) {
        ESP_LOGE(TAG, "Erreur lecture status");
        return false;
    }

    // Activation autorisation ecriture RTC
    if (!this->write_byte(0x07, status | 0x10)) {
        ESP_LOGE(TAG, "Erreur activation WRTC");
        return false;
    }

    uint8_t data[7];

    data[0] = dec_to_bcd(now.second);
    data[1] = dec_to_bcd(now.minute);

    // Bit MIL = 1 : format 24 heures
    data[2] = dec_to_bcd(now.hour) | 0x80;

    data[3] = dec_to_bcd(now.day_of_month);
    data[4] = dec_to_bcd(now.month);
    data[5] = dec_to_bcd(now.year % 100);
    data[6] = (now.day_of_week - 1) % 7;

    bool success = this->write_bytes(0x00, data, 7);

    // Desactivation WRTC
    if (!this->write_byte(0x07, status & ~0x10)) {
        ESP_LOGE(TAG, "Erreur desactivation WRTC");
        return false;
    }

    if (success) {
        ESP_LOGI(TAG, "Ecriture RTC reussie");
    }

    return success;
    }



}  // namespace isl1208
}  // namespace esphome
