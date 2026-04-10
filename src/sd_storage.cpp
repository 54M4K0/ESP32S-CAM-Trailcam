#include "sd_storage.h"

#include <FS.h>
#include <SD_MMC.h>
#include "app_config.h"

namespace {

bool gAvailable = false;

String buildFolderPath(uint32_t captureIndex) {
  const uint32_t bucket = captureIndex / 100U;
  char path[24];
  snprintf(path, sizeof(path), "/captures/%04lu", static_cast<unsigned long>(bucket));
  return String(path);
}

String buildFilename(uint32_t captureIndex, camera_profiles::LightLevel level, bool irEnabled) {
  char filename[48];
  snprintf(filename, sizeof(filename), "img_%06lu_%s_%s.jpg",
           static_cast<unsigned long>(captureIndex), camera_profiles::toString(level),
           irEnabled ? "ir" : "ambient");
  return String(filename);
}

bool ensureDir(fs::FS& fs, const String& path) {
  if (fs.exists(path)) {
    return true;
  }
  return fs.mkdir(path);
}

}  // namespace

namespace sd_storage {

bool begin() {
  if (!app::kConfig.capture.sdEnabledByDefault) {
    gAvailable = false;
    return false;
  }

  gAvailable = SD_MMC.begin("/sdcard", true, false, SDMMC_FREQ_DEFAULT);
  if (!gAvailable) {
    Serial.println("SD_MMC mount failed");
    return false;
  }

  if (SD_MMC.cardType() == CARD_NONE) {
    Serial.println("No SD card detected");
    gAvailable = false;
    return false;
  }

  ensureDir(SD_MMC, "/captures");
  return true;
}

bool available() {
  return gAvailable;
}

SaveResult saveJpeg(const camera_fb_t& frame, uint32_t captureIndex, camera_profiles::LightLevel level,
                    bool irEnabled) {
  if (!gAvailable) {
    return {false, "", "SD storage unavailable"};
  }

  const String folder = buildFolderPath(captureIndex);
  if (!ensureDir(SD_MMC, folder)) {
    return {false, "", "Failed to create capture folder"};
  }

  const String path = folder + "/" + buildFilename(captureIndex, level, irEnabled);
  File file = SD_MMC.open(path, FILE_WRITE);
  if (!file) {
    return {false, path, "Failed to open JPEG for writing"};
  }

  const size_t written = file.write(frame.buf, frame.len);
  file.close();
  if (written != frame.len) {
    return {false, path, "Incomplete SD write"};
  }

  return {true, path, ""};
}

}  // namespace sd_storage
