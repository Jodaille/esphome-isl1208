
#pragma once

#include "esphome.h"
#include "esphome/core/time.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/text_sensor/text_sensor.h"

namespace esphome {
namespace isl1208 {

class ISL1208 : public PollingComponent, public i2c::I2CDevice {
 public:
  void setup() override;
  void update() override;
  void dump_config() override;

  void set_time_sensor(text_sensor::TextSensor *sensor) {
    time_sensor_ = sensor;
  }

  void set_date_sensor(text_sensor::TextSensor *sensor) {
    date_sensor_ = sensor;
  }

  bool write_time(ESPTime now);

 protected:
  text_sensor::TextSensor *time_sensor_{nullptr};
  text_sensor::TextSensor *date_sensor_{nullptr};

  uint8_t bcd_to_dec(uint8_t val);
  uint8_t dec_to_bcd(uint8_t val);

  bool read_clock(ESPTime &now);
};

}  // namespace isl1208
}  // namespace esphome
