# Trailcam ESP32-CAM Firmware

PlatformIO firmware for an AI-Thinker ESP32-CAM trail camera that wakes from an AM312 PIR, captures a JPEG, saves it to the onboard microSD card, and returns to deep sleep.

## Hardware assumptions

- Board: AI-Thinker ESP32-CAM with PSRAM
- PIR output: GPIO13 for deep-sleep wake
- IR LED MOSFET gate: GPIO12, active high
- microSD: default image storage using `SD_MMC` in 1-bit mode
- Stealth boot: status LEDs forced off immediately at startup

## Capture behavior

- The ESP32-CAM spends most of its time in deep sleep and wakes on PIR motion.
- Every 10th PIR wake, the OV2640 is sampled to estimate scene brightness.
- Day and night camera tuning are applied based on the sampled or cached light profile.
- Night captures enable the 850 nm IR LED array through the external MOSFET.
- One warmup frame is discarded before the final JPEG is taken.
- JPEG files are stored under `/captures/<bucket>/img_<index>_<mode>_<lighting>.jpg`.

## Project layout

- `include/app_config.h`: behavior constants and tunables
- `include/board_pins.h`: ESP32-CAM and peripheral pin mapping
- `src/camera_service.cpp`: OV2640 init, tuning, luma estimate, and capture flow
- `src/sd_storage.cpp`: SD card mounting and JPEG persistence
- `src/persistent_state.cpp`: RTC-retained state across deep sleep
- `src/power_manager.cpp`: stealth boot and deep-sleep wake configuration
- `src/trailcam_app.cpp`: application orchestration

## Later extensions

The code is intentionally split so later work can add:

- Wi-Fi upload to an Android phone or Raspberry Pi
- queued upload retries while SD remains the local source of truth
- AI object classification as a post-capture step or an off-device pipeline
