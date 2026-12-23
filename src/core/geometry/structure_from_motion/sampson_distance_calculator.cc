#include "core/geometry/structure_from_motion/sampson_distance_calculator.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

bool SampsonDistance::IsDegenerate() const {
  return !(squared_gradient_norm_ > kMinSquaredGradientNorm_);
}

double SampsonDistance::SquaredDistance() const {
  return epipolar_ * epipolar_ / std::max(squared_gradient_norm_, kMinSquaredGradientNorm_);
}

double SampsonDistance::SignedDistance() const {
  return epipolar_ / std::sqrt(std::max(squared_gradient_norm_, kMinSquaredGradientNorm_));
}

double SampsonDistance::epipolar() const {
  return epipolar_;
}

void SampsonDistance::set_epipolar(double epipolar) {
  epipolar_ = epipolar;
}

double SampsonDistance::squared_gradient_norm() const {
  return squared_gradient_norm_;
}

void SampsonDistance::set_squared_gradient_norm(double squared_gradient_norm) {
  squared_gradient_norm_ = squared_gradient_norm;
}

SampsonDistance SampsonDistanceCalculator::Run(const Eigen::Matrix3d& matrix,
                                               const Eigen::Vector2d& first_point,
                                               const Eigen::Vector2d& second_point) {
  const Eigen::Vector3d first(first_point(0), first_point(1), 1.0);
  const Eigen::Vector3d second(second_point(0), second_point(1), 1.0);
  const Eigen::Vector3d line_in_second = matrix * first;
  const Eigen::Vector3d line_in_first = matrix.transpose() * second;
  SampsonDistance distance;
  distance.set_epipolar(second.dot(line_in_second));
  distance.set_squared_gradient_norm(line_in_second.head<2>().squaredNorm() +
                                     line_in_first.head<2>().squaredNorm());
  return distance;
}

}  // namespace phase::core::geometry
