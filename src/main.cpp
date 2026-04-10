#include <Arduino.h>

#include "app_config.h"
#include "power_manager.h"
#include "trailcam_app.h"

void setup() {
  power_manager::prepareStealthBoot();
  Serial.begin(app::kSerialBaudRate);
  delay(50);
  trailcam_app::run();
}

void loop() {
  delay(1000);
}
