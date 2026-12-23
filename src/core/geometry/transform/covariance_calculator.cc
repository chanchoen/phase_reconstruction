#include "core/geometry/transform/covariance_calculator.h"

#include "core/geometry/transform/rotation_matrix_calculator.h"

namespace phase::core::geometry {

Eigen::Matrix3f CovarianceCalculator::Run(const Eigen::Vector3f& log_scale,
                                          const Eigen::Vector4f& quaternion_wxyz) {
  const Eigen::Matrix3f rotation = RotationMatrixCalculator::Run(quaternion_wxyz);
  const Eigen::Matrix3f rotation_scale = rotation * log_scale.array().exp().matrix().asDiagonal();
  const Eigen::Matrix3f covariance = rotation_scale * rotation_scale.transpose();
  return 0.5f * (covariance + covariance.transpose());
}

}  // namespace phase::core::geometry
