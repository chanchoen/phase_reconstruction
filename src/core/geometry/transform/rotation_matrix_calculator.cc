#include "core/geometry/transform/rotation_matrix_calculator.h"

#include <cmath>

namespace phase::core::geometry {

Eigen::Matrix3f RotationMatrixCalculator::Run(const Eigen::Vector4f& quaternion_wxyz) {
  const float squared_norm = quaternion_wxyz.squaredNorm();
  if (!(squared_norm > kMinimumSquaredNorm_) || !std::isfinite(squared_norm)) {
    return Eigen::Matrix3f::Identity();
  }
  const Eigen::Vector4f unit = quaternion_wxyz / std::sqrt(squared_norm);
  const float w = unit(0);
  const float x = unit(1);
  const float y = unit(2);
  const float z = unit(3);

  Eigen::Matrix3f rotation;
  rotation << 1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y - w * z), 2.0f * (x * z + w * y),
      2.0f * (x * y + w * z), 1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z - w * x),
      2.0f * (x * z - w * y), 2.0f * (y * z + w * x), 1.0f - 2.0f * (x * x + y * y);
  return rotation;
}

}  // namespace phase::core::geometry
