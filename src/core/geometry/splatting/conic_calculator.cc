#include "core/geometry/splatting/conic_calculator.h"

#include <cmath>

namespace phase::core::geometry {

const Eigen::Vector3f& ScreenConic::conic() const {
  return conic_;
}

Eigen::Vector3f& ScreenConic::conic() {
  return conic_;
}

void ScreenConic::set_conic(const Eigen::Vector3f& conic) {
  conic_ = conic;
}

float ScreenConic::determinant() const {
  return determinant_;
}

void ScreenConic::set_determinant(float determinant) {
  determinant_ = determinant;
}

float ScreenConic::radius_pixels() const {
  return radius_pixels_;
}

void ScreenConic::set_radius_pixels(float radius_pixels) {
  radius_pixels_ = radius_pixels;
}

bool ScreenConic::is_valid() const {
  return is_valid_;
}

void ScreenConic::set_is_valid(bool is_valid) {
  is_valid_ = is_valid;
}

ScreenConic ConicCalculator::Run(const Eigen::Matrix2f& covariance) {
  ScreenConic result;
  if (!covariance.allFinite()) {
    return result;
  }
  const float variance_x = covariance(0, 0);
  const float covariance_xy = 0.5f * (covariance(0, 1) + covariance(1, 0));
  const float variance_y = covariance(1, 1);
  const float determinant = variance_x * variance_y - covariance_xy * covariance_xy;
  if (!(variance_x > 0.0f) || !(variance_y > 0.0f) || !(determinant > 0.0f)) {
    return result;
  }

  const float inverse_determinant = 1.0f / determinant;
  const Eigen::Vector3f conic(variance_y * inverse_determinant,
                              -covariance_xy * inverse_determinant,
                              variance_x * inverse_determinant);
  result.set_conic(conic);
  result.set_determinant(determinant);

  const float half_trace = 0.5f * (variance_x + variance_y);
  const float half_difference = 0.5f * (variance_x - variance_y);
  const float largest_eigenvalue =
      half_trace + std::sqrt(half_difference * half_difference + covariance_xy * covariance_xy);
  const float radius_pixels = kSigmaExtent_ * std::sqrt(largest_eigenvalue);
  result.set_radius_pixels(radius_pixels);
  result.set_is_valid(conic.allFinite() && std::isfinite(radius_pixels));
  return result;
}

}  // namespace phase::core::geometry
