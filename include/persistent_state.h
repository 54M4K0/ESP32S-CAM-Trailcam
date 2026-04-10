#pragma once

#include <Arduino.h>
#include "camera_profiles.h"

namespace persistent_state {

struct RTCState {
  uint32_t bootCount;
  uint32_t pirTriggerCount;
  uint32_t captureCount;
  uint32_t lastCheckTriggerCount;
  camera_profiles::LightLevel lastLightLevel;
  bool lastCaptureSavedToSd;
};

RTCState& state();
void onBoot();
bool shouldRefreshLightLevel(uint32_t interval);
void recordLightLevel(camera_profiles::LightLevel level);
void recordCapture(bool savedToSd);

}  // namespace persistent_state
