#include "trailcam_app.h"

#include <Arduino.h>
#include "app_config.h"
#include "camera_profiles.h"
#include "camera_service.h"
#include "ir_illumination.h"
#include "persistent_state.h"
#include "power_manager.h"
#include "sd_storage.h"

namespace {

void logWakeReason() {
  const esp_sleep_wakeup_cause_t wakeReason = esp_sleep_get_wakeup_cause();
  Serial.printf("Wake reason: %d\n", static_cast<int>(wakeReason));
}

camera_profiles::LightLevel resolveLightLevel() {
  persistent_state::RTCState& state = persistent_state::state();
  if (!persistent_state::shouldRefreshLightLevel(app::kConfig.capture.dayNightCheckInterval)) {
    Serial.printf("Reusing cached light profile: %s\n", camera_profiles::toString(state.lastLightLevel));
    return state.lastLightLevel;
  }

  camera_profiles::LightLevel sampled = camera_service::estimateLightLevel();
  if (sampled == camera_profiles::LightLevel::kUnknown) {
    sampled = state.lastLightLevel == camera_profiles::LightLevel::kUnknown
                  ? camera_profiles::LightLevel::kDay
                  : state.lastLightLevel;
  }
  persistent_state::recordLightLevel(sampled);
  Serial.printf("Sampled light profile: %s\n", camera_profiles::toString(sampled));
  return sampled;
}

void logState(const persistent_state::RTCState& state) {
  Serial.printf("Boot=%lu PIR=%lu Captures=%lu LastMode=%s\n",
                static_cast<unsigned long>(state.bootCount),
                static_cast<unsigned long>(state.pirTriggerCount),
                static_cast<unsigned long>(state.captureCount),
                camera_profiles::toString(state.lastLightLevel));
}

}  // namespace

namespace trailcam_app {

void run() {
  persistent_state::onBoot();
  const persistent_state::RTCState& state = persistent_state::state();
  logWakeReason();
  logState(state);

  ir_illumination::begin();
  delay(app::kConfig.timing.pirSettleMs);

  const bool sdReady = sd_storage::begin();
  Serial.printf("SD ready: %s\n", sdReady ? "yes" : "no");

  if (!camera_service::begin()) {
    Serial.println("Camera init failed, returning to deep sleep");
    ir_illumination::shutdown();
    power_manager::enterDeepSleep();
    return;
  }

  const camera_profiles::LightLevel lightLevel = resolveLightLevel();
  const bool useIr = lightLevel == camera_profiles::LightLevel::kNight;
  ir_illumination::setEnabled(useIr);

  const int jpegQuality =
      useIr ? app::kConfig.capture.jpegQualityNight : app::kConfig.capture.jpegQualityDay;
  camera_service::CaptureResult capture = camera_service::capture(lightLevel, useIr, jpegQuality);

  bool savedToSd = false;
  if (capture.ok) {
    sd_storage::SaveResult saveResult =
        sd_storage::saveJpeg(*capture.frame, state.captureCount + 1U, lightLevel, useIr);
    savedToSd = saveResult.ok;
    if (saveResult.ok) {
      Serial.printf("Saved JPEG to %s\n", saveResult.path.c_str());
    } else {
      Serial.printf("Capture save failed: %s (%s)\n", saveResult.error.c_str(), saveResult.path.c_str());
    }
  } else {
    Serial.printf("Capture failed: %s\n", capture.error.c_str());
  }

  camera_service::release(capture.frame);
  persistent_state::recordCapture(savedToSd);
  ir_illumination::shutdown();
  camera_service::powerDown();
  Serial.println("Entering deep sleep");
  power_manager::enterDeepSleep();
}

}  // namespace trailcam_app
