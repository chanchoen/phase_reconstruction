#ifndef CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_EVALUATOR_H_
#define CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_EVALUATOR_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class SphericalHarmonicsEvaluator {
 public:
  using CoefficientRow = Eigen::Ref<const Eigen::RowVectorXf, 0, Eigen::InnerStride<>>;

  static Eigen::Vector3f Run(const CoefficientRow& coefficients, int degree,
                             const Eigen::Vector3f& view_direction_world);

 private:
  static constexpr int kChannelCount_ = 3;
  static constexpr float kColorOffset_ = 0.5f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_SPHERICAL_HARMONICS_EVALUATOR_H_
