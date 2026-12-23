#ifndef CORE_GEOMETRY_TRANSFORM_ROTATION_MATRIX_CALCULATOR_H_
#define CORE_GEOMETRY_TRANSFORM_ROTATION_MATRIX_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class RotationMatrixCalculator {
 public:
  static Eigen::Matrix3f Run(const Eigen::Vector4f& quaternion_wxyz);

 private:
  static constexpr float kMinimumSquaredNorm_ = 1e-20f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_TRANSFORM_ROTATION_MATRIX_CALCULATOR_H_
