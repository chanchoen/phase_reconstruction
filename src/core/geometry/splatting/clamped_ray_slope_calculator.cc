#include "core/geometry/splatting/clamped_ray_slope_calculator.h"

#include <algorithm>

namespace phase::core::geometry {

float ClampedRaySlope::slope() const {
  return slope_;
}

void ClampedRaySlope::set_slope(float slope) {
  slope_ = slope;
}

bool ClampedRaySlope::is_clamped() const {
  return is_clamped_;
}

void ClampedRaySlope::set_is_clamped(bool is_clamped) {
  is_clamped_ = is_clamped;
}

ClampedRaySlope ClampedRaySlopeCalculator::Run(float slope, float principal_point,
                                               float focal_length, int image_extent,
                                               float frustum_margin) {
  const float extent = static_cast<float>(image_extent);
  const float tan_half_fov = 0.5f * extent / focal_length;
  const float slack = (frustum_margin - 1.0f) * tan_half_fov;
  const float limit_negative = -(principal_point / focal_length + slack);
  const float limit_positive = (extent - principal_point) / focal_length + slack;
  ClampedRaySlope clamped;
  clamped.set_slope(std::min(std::max(slope, limit_negative), limit_positive));
  clamped.set_is_clamped(slope < limit_negative || slope > limit_positive);
  return clamped;
}

}  // namespace phase::core::geometry
