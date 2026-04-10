#include "camera_service.h"

#include <Arduino.h>
#include "app_config.h"
#include "board_pins.h"
#include "esp_heap_caps.h"
#include "img_converters.h"
#include "sensor.h"

namespace {

sensor_t* gSensor = nullptr;

void logMessage(const String& message) {
  if (app::kVerboseLogging) {
    Serial.println(message);
  }
}

void applyDayTuning(sensor_t& sensor, int jpegQuality) {
  sensor.set_quality(&sensor, jpegQuality);
  sensor.set_brightness(&sensor, 0);
  sensor.set_contrast(&sensor, 1);
  sensor.set_saturation(&sensor, 0);
  sensor.set_gain_ctrl(&sensor, 1);
  sensor.set_exposure_ctrl(&sensor, 1);
  sensor.set_aec2(&sensor, 1);
  sensor.set_awb_gain(&sensor, 1);
  sensor.set_wb_mode(&sensor, 0);
  sensor.set_raw_gma(&sensor, 1);
  sensor.set_special_effect(&sensor, 0);
  sensor.set_framesize(&sensor, FRAMESIZE_UXGA);
}

void applyNightTuning(sensor_t& sensor, int jpegQuality) {
  sensor.set_quality(&sensor, jpegQuality);
  sensor.set_brightness(&sensor, 1);
  sensor.set_contrast(&sensor, 0);
  sensor.set_saturation(&sensor, -2);
  sensor.set_gain_ctrl(&sensor, 1);
  sensor.set_agc_gain(&sensor, 18);
  sensor.set_exposure_ctrl(&sensor, 1);
  sensor.set_aec2(&sensor, 1);
  sensor.set_ae_level(&sensor, 1);
  sensor.set_raw_gma(&sensor, 1);
  sensor.set_special_effect(&sensor, 2);
  sensor.set_framesize(&sensor, FRAMESIZE_XGA);
}

camera_fb_t* grabFrame() {
  camera_fb_t* frame = esp_camera_fb_get();
  if (frame == nullptr) {
    logMessage("Camera frame grab failed");
  }
  return frame;
}

camera_service::LumaStats computeMeanLuma(camera_fb_t* frame) {
  camera_service::LumaStats stats{0};
  if (frame == nullptr) {
    return stats;
  }

  if (frame->format == PIXFORMAT_GRAYSCALE) {
    uint32_t total = 0;
    for (size_t i = 0; i < frame->len; ++i) {
      total += frame->buf[i];
    }
    stats.mean = static_cast<uint16_t>(total / frame->len);
    return stats;
  }

  const size_t rgbLength = static_cast<size_t>(frame->width) * frame->height * 3U;
  uint8_t* rgb = static_cast<uint8_t*>(heap_caps_malloc(rgbLength, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (rgb == nullptr) {
    rgb = static_cast<uint8_t*>(heap_caps_malloc(rgbLength, MALLOC_CAP_8BIT));
    if (rgb == nullptr) {
      logMessage("Failed to allocate buffer for luma estimate");
      return stats;
    }
  }

  const bool converted = fmt2rgb888(frame->buf, frame->len, frame->format, rgb);
  if (!converted) {
    heap_caps_free(rgb);
    logMessage("JPEG to RGB conversion failed during luma sample");
    return stats;
  }

  uint64_t total = 0;
  const size_t pixels = static_cast<size_t>(frame->width) * frame->height;
  for (size_t pixel = 0; pixel < pixels; ++pixel) {
    const size_t base = pixel * 3;
    const uint8_t r = rgb[base];
    const uint8_t g = rgb[base + 1];
    const uint8_t b = rgb[base + 2];
    total += (static_cast<uint16_t>(r) * 30U + static_cast<uint16_t>(g) * 59U +
              static_cast<uint16_t>(b) * 11U) /
             100U;
  }
  heap_caps_free(rgb);
  stats.mean = static_cast<uint16_t>(total / pixels);
  return stats;
}

}  // namespace

namespace camera_service {

bool begin() {
  camera_config_t config = board::makeCameraConfig();
  if (psramFound()) {
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.frame_size = FRAMESIZE_SVGA;
  }

  const esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("esp_camera_init failed: 0x%x\n", err);
    return false;
  }

  gSensor = esp_camera_sensor_get();
  return gSensor != nullptr && applyProfile(camera_profiles::LightLevel::kDay, app::kConfig.capture.jpegQualityDay);
}

bool applyProfile(camera_profiles::LightLevel level, int jpegQuality) {
  if (gSensor == nullptr) {
    return false;
  }

  switch (level) {
    case camera_profiles::LightLevel::kNight:
      applyNightTuning(*gSensor, jpegQuality);
      break;
    case camera_profiles::LightLevel::kDay:
    case camera_profiles::LightLevel::kUnknown:
    default:
      applyDayTuning(*gSensor, jpegQuality);
      break;
  }
  return true;
}

LumaStats sampleLuma() {
  if (gSensor == nullptr) {
    return {0};
  }

  framesize_t originalSize = gSensor->status.framesize;
  pixformat_t originalFormat = gSensor->pixformat;
  gSensor->set_pixformat(gSensor, PIXFORMAT_JPEG);
  gSensor->set_framesize(gSensor, FRAMESIZE_QQVGA);
  delay(app::kConfig.timing.cameraWarmupMs);
  camera_fb_t* frame = grabFrame();
  LumaStats stats = computeMeanLuma(frame);
  if (frame != nullptr) {
    esp_camera_fb_return(frame);
  }
  gSensor->set_framesize(gSensor, originalSize);
  gSensor->set_pixformat(gSensor, originalFormat);
  return stats;
}

camera_profiles::LightLevel estimateLightLevel() {
  const LumaStats stats = sampleLuma();
  Serial.printf("Mean luma sample: %u\n", stats.mean);

  if (stats.mean >= app::kConfig.lux.dayMeanLuma) {
    return camera_profiles::LightLevel::kDay;
  }
  if (stats.mean <= app::kConfig.lux.nightMeanLuma) {
    return camera_profiles::LightLevel::kNight;
  }
  return camera_profiles::LightLevel::kUnknown;
}

CaptureResult capture(camera_profiles::LightLevel level, bool irEnabled, int jpegQuality) {
  if (!applyProfile(level, jpegQuality)) {
    return {false, nullptr, level, "Failed to apply camera profile"};
  }

  delay(app::kConfig.timing.cameraWarmupMs);
  camera_fb_t* warmup = grabFrame();
  if (warmup != nullptr) {
    esp_camera_fb_return(warmup);
  }

  delay(irEnabled ? app::kConfig.timing.irPreFlashMs : 25);
  camera_fb_t* finalFrame = grabFrame();
  if (finalFrame == nullptr) {
    return {false, nullptr, level, "Final JPEG capture failed"};
  }

  return {true, finalFrame, level, ""};
}

void release(camera_fb_t* frame) {
  if (frame != nullptr) {
    esp_camera_fb_return(frame);
  }
}

void powerDown() {
  esp_camera_deinit();
  gSensor = nullptr;
  pinMode(board::kCameraPins.pwdn, OUTPUT);
  digitalWrite(board::kCameraPins.pwdn, HIGH);
}

}  // namespace camera_service
