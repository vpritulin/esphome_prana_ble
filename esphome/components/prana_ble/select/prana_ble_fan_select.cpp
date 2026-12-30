#include "esphome/core/log.h"
#include "prana_ble_fan_select.h"

namespace esphome {
namespace prana_ble {

static const char *const FAN_MODE_NIGHT = "Night";
static const char *const FAN_MODE_BOOST = "Boost";

PranaFanMode get_mode_from_string(const std::string& mode_string)
{
  for(int i=0; i < PRANA_FAN_MODES.size(); i++)
  {
    if(PRANA_FAN_MODES[i] == mode_string)
      return static_cast<PranaFanMode>(i);
  }
  return PranaFanMode::Manual;
}

void PranaBLEFanSelect::control(const std::string &value) {
  if (!this->parent_->is_connected() || !this->parent_->has_status()) {
    ESP_LOGW(TAG, "Not connected, cannot handle control call yet.");
    return;
  }
  if(value == FAN_MODE_NIGHT)
  {
    this->parent_->set_night_mode(true);
    this->publish_state(value);
    return;
  }

  if(value == FAN_MODE_BOOST)
  {
    if(this->parent_->get_night_mode())
      this->parent_->set_night_mode(false);
    if(!this->parent_->get_boost())
      this->parent_->command_high_speed();
    this->publish_state(value);
    return;
  }

  auto ival = get_mode_from_string(value);
  // Night and Boost are left by changing the speed: up from Night, down from Boost (the maximum)
  bool leave_special = this->parent_->get_boost() || this->parent_->get_night_mode();
  if(this->parent_->get_boost())
    this->parent_->command_fans_speed_down();
  else if(this->parent_->get_night_mode())
    this->parent_->set_night_mode(false);

  if(parent_->get_fan_mode() != ival)
  {
    ESP_LOGW(TAG, "Setting value: %s %i", value.c_str(), ival);
    parent_->set_auto_mode(ival);
    this->publish_state(value);
  }
  else if(leave_special)
    this->publish_state(value);
}

void PranaBLEFanSelect::on_status(const PranaStatusPacket *data) {
  if(data == nullptr)
    return;
  if(data->boost)
  {
    this->publish_state(FAN_MODE_BOOST);
    return;
  }
  if(data->night_mode)
  {
    this->publish_state(FAN_MODE_NIGHT);
    return;
  }
  auto mode = data->fan_mode;
  if(mode >= PRANA_FAN_MODES.size())
  {
    ESP_LOGE(TAG, "Incorrect fan mode: %i", mode);
    return;
  }

  this->publish_state(PRANA_FAN_MODES[mode]);
}
void PranaBLEFanSelect::dump_config() {
  LOG_SELECT("", describe().c_str(), this);
}
std::string PranaBLEFanSelect::describe() { return "Prana BLE Select Fan"; }
}  // namespace prana_ble
}  // namespace esphome