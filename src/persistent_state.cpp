#include "persistent_state.h"

namespace {

RTC_DATA_ATTR persistent_state::RTCState gState = {
    0,
    0,
    0,
    0,
    camera_profiles::LightLevel::kUnknown,
    false,
};

}  // namespace

namespace persistent_state {

RTCState& state() {
  return gState;
}

void onBoot() {
  gState.bootCount++;
  gState.pirTriggerCount++;
}

bool shouldRefreshLightLevel(uint32_t interval) {
  return gState.pirTriggerCount == 1 ||
         (gState.pirTriggerCount - gState.lastCheckTriggerCount) >= interval ||
         gState.lastLightLevel == camera_profiles::LightLevel::kUnknown;
}

void recordLightLevel(camera_profiles::LightLevel level) {
  if (level != camera_profiles::LightLevel::kUnknown) {
    gState.lastLightLevel = level;
  }
  gState.lastCheckTriggerCount = gState.pirTriggerCount;
}

void recordCapture(bool savedToSd) {
  gState.captureCount++;
  gState.lastCaptureSavedToSd = savedToSd;
}

}  // namespace persistent_state
