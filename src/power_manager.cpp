#include "power_manager.h"

#include <Arduino.h>
#include "board_pins.h"
#include "driver/rtc_io.h"
#include "esp_sleep.h"

namespace power_manager {

void prepareStealthBoot() {
  pinMode(board::kStatusLedPin, OUTPUT);
  digitalWrite(board::kStatusLedPin, LOW);

  pinMode(4, OUTPUT);
  digitalWrite(4, LOW);

  pinMode(board::kIrLedPin, OUTPUT);
  digitalWrite(board::kIrLedPin, LOW);

  pinMode(static_cast<uint8_t>(board::kPirWakePin), INPUT);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
}

void configureWakeup() {
  rtc_gpio_pullup_dis(board::kPirWakePin);
  rtc_gpio_pulldown_en(board::kPirWakePin);
  esp_sleep_enable_ext0_wakeup(board::kPirWakePin, HIGH);
}

void enterDeepSleep() {
  configureWakeup();
  delay(20);
  esp_deep_sleep_start();
}

}  // namespace power_manager
