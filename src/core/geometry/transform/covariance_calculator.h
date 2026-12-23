#ifndef CORE_GEOMETRY_TRANSFORM_COVARIANCE_CALCULATOR_H_
#define CORE_GEOMETRY_TRANSFORM_COVARIANCE_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class CovarianceCalculator {
 public:
  static Eigen::Matrix3f Run(const Eigen::Vector3f& log_scale,
                             const Eigen::Vector4f& quaternion_wxyz);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_TRANSFORM_COVARIANCE_CALCULATOR_H_
