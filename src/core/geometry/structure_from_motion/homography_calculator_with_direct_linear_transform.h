#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_HOMOGRAPHY_CALCULATOR_WITH_DIRECT_LINEAR_TRANSFORM_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_HOMOGRAPHY_CALCULATOR_WITH_DIRECT_LINEAR_TRANSFORM_H_

#include <optional>

#include "core/geometry/structure_from_motion/normal_matrix_null_vector_calculator.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class HomographyCalculatorWithDirectLinearTransform {
 public:
  using Points = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  static std::optional<Eigen::Matrix3d> Run(const Points& first_points,
                                            const Points& second_points);

  static constexpr Eigen::Index kMinPointCount_ = 4;

 private:
  static NormalMatrixNullVectorCalculator::NormalMatrix CalculateNormalMatrix(
      const Points& first_points, const Points& second_points);

  static constexpr double kMinDeterminant_ = 1e-12;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_HOMOGRAPHY_CALCULATOR_WITH_DIRECT_LINEAR_TRANSFORM_H_
