#pragma once

#include <Arduino.h>
#include "esp_camera.h"

namespace board {

struct CameraPins {
  int pwdn;
  int reset;
  int xclk;
  int sda;
  int scl;
  int d7;
  int d6;
  int d5;
  int d4;
  int d3;
  int d2;
  int d1;
  int d0;
  int vsync;
  int href;
  int pclk;
};

constexpr CameraPins kCameraPins = {
    32,  // pwdn
    -1,  // reset
    0,   // xclk
    26,  // sda
    27,  // scl
    35,  // d7
    34,  // d6
    39,  // d5
    36,  // d4
    21,  // d3
    19,  // d2
    18,  // d1
    5,   // d0
    25,  // vsync
    23,  // href
    22   // pclk
};

constexpr gpio_num_t kPirWakePin = GPIO_NUM_13;
constexpr uint8_t kIrLedPin = 12;
constexpr uint8_t kStatusLedPin = 33;
constexpr bool kIrLedActiveLevel = HIGH;

inline camera_config_t makeCameraConfig() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = kCameraPins.d0;
  config.pin_d1 = kCameraPins.d1;
  config.pin_d2 = kCameraPins.d2;
  config.pin_d3 = kCameraPins.d3;
  config.pin_d4 = kCameraPins.d4;
  config.pin_d5 = kCameraPins.d5;
  config.pin_d6 = kCameraPins.d6;
  config.pin_d7 = kCameraPins.d7;
  config.pin_xclk = kCameraPins.xclk;
  config.pin_pclk = kCameraPins.pclk;
  config.pin_vsync = kCameraPins.vsync;
  config.pin_href = kCameraPins.href;
  config.pin_sccb_sda = kCameraPins.sda;
  config.pin_sccb_scl = kCameraPins.scl;
  config.pin_pwdn = kCameraPins.pwdn;
  config.pin_reset = kCameraPins.reset;
  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_UXGA;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 10;
  config.fb_count = 2;
  return config;
}

}  // namespace board
