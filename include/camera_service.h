#pragma once

#include <Arduino.h>
#include "camera_profiles.h"
#include "esp_camera.h"

namespace camera_service {

struct LumaStats {
  uint16_t mean;
};

struct CaptureResult {
  bool ok;
  camera_fb_t* frame;
  camera_profiles::LightLevel lightLevel;
  String error;
};

bool begin();
bool applyProfile(camera_profiles::LightLevel level, int jpegQuality);
camera_profiles::LightLevel estimateLightLevel();
LumaStats sampleLuma();
CaptureResult capture(camera_profiles::LightLevel level, bool irEnabled, int jpegQuality);
void release(camera_fb_t* frame);
void powerDown();

}  // namespace camera_service
