#pragma once

namespace camera_profiles {

enum class LightLevel {
  kUnknown,
  kDay,
  kNight,
};

const char* toString(LightLevel level);

}  // namespace camera_profiles
