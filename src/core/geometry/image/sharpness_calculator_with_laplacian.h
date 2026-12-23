#ifndef CORE_GEOMETRY_IMAGE_SHARPNESS_CALCULATOR_WITH_LAPLACIAN_H_
#define CORE_GEOMETRY_IMAGE_SHARPNESS_CALCULATOR_WITH_LAPLACIAN_H_

#include <optional>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class SharpnessCalculatorWithLaplacian {
 public:
  static std::optional<float> Run(const Eigen::MatrixXf& gray);

 private:
  static double LaplacianAt(const Eigen::MatrixXf& gray, Eigen::Index row, Eigen::Index column);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_SHARPNESS_CALCULATOR_WITH_LAPLACIAN_H_
