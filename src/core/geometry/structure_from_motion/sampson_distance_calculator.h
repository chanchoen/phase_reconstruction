#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_SAMPSON_DISTANCE_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_SAMPSON_DISTANCE_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class SampsonDistance {
 public:
  static constexpr double kMinSquaredGradientNorm_ = 1e-18;

  bool IsDegenerate() const;
  double SquaredDistance() const;
  double SignedDistance() const;

  double epipolar() const;
  void set_epipolar(double epipolar);
  double squared_gradient_norm() const;
  void set_squared_gradient_norm(double squared_gradient_norm);

 private:
  double epipolar_ = 0.0;
  double squared_gradient_norm_ = 0.0;
};

class SampsonDistanceCalculator {
 public:
  static SampsonDistance Run(const Eigen::Matrix3d& matrix, const Eigen::Vector2d& first_point,
                             const Eigen::Vector2d& second_point);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_SAMPSON_DISTANCE_CALCULATOR_H_
