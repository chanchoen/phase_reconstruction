#ifndef CORE_GEOMETRY_SPLATTING_GAUSSIAN_TINT_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_GAUSSIAN_TINT_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

class GaussianTintCalculator {
 public:
  static constexpr float kShadeFloor_ = 0.45f;

  static domain::splat::GaussianSet Run(const domain::splat::GaussianSet& gaussians,
                                        const Eigen::Vector3f& tint);

 private:
  static constexpr float kColorOffset_ = 0.5f;
  static constexpr float kRedLuma_ = 0.2126f;
  static constexpr float kGreenLuma_ = 0.7152f;
  static constexpr float kBlueLuma_ = 0.0722f;
  static constexpr int kChannelCount_ = 3;

  static float CalculateLuma(const Eigen::Vector3f& color);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_GAUSSIAN_TINT_CALCULATOR_H_
