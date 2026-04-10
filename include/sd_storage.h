#pragma once

#include <Arduino.h>
#include "camera_profiles.h"
#include "esp_camera.h"

namespace sd_storage {

struct SaveResult {
  bool ok;
  String path;
  String error;
};

bool begin();
bool available();
SaveResult saveJpeg(const camera_fb_t& frame, uint32_t captureIndex, camera_profiles::LightLevel level, bool irEnabled);

}  // namespace sd_storage
