#include "camera_profiles.h"

namespace camera_profiles {

const char* toString(LightLevel level) {
  switch (level) {
    case LightLevel::kDay:
      return "day";
    case LightLevel::kNight:
      return "night";
    case LightLevel::kUnknown:
    default:
      return "unknown";
  }
}

}  // namespace camera_profiles
