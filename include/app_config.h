#pragma once

#include <Arduino.h>

namespace app {

struct TimingConfig {
  uint32_t pirSettleMs;
  uint32_t irPreFlashMs;
  uint32_t cameraWarmupMs;
};

struct CaptureConfig {
  uint32_t captureSequence;
  uint32_t dayNightCheckInterval;
  int jpegQualityDay;
  int jpegQualityNight;
  bool sdEnabledByDefault;
};

struct LuxThresholds {
  uint16_t dayMeanLuma;
  uint16_t nightMeanLuma;
};

struct AppConfig {
  TimingConfig timing;
  CaptureConfig capture;
  LuxThresholds lux;
};

constexpr AppConfig kConfig = {
    {200, 120, 80},
    {0, 10, 10, 12, true},
    {95, 70},
};

constexpr uint32_t kSerialBaudRate = 115200;
constexpr bool kVerboseLogging = true;

}  // namespace app
