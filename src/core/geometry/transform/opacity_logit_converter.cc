#include "core/geometry/transform/opacity_logit_converter.h"

#include <cmath>

namespace phase::core::geometry {

float OpacityLogitConverter::ToOpacity(float logit) {
  return 1.0f / (1.0f + std::exp(-logit));
}

double OpacityLogitConverter::ToOpacity(double logit) {
  return 1.0 / (1.0 + std::exp(-logit));
}

float OpacityLogitConverter::ToLogit(float opacity) {
  return std::log(opacity / (1.0f - opacity));
}

double OpacityLogitConverter::ToLogit(double opacity) {
  return std::log(opacity / (1.0 - opacity));
}

}  // namespace phase::core::geometry
