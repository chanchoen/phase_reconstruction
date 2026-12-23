#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_FUNDAMENTAL_MATRIX_CALCULATOR_WITH_EIGHT_POINTS_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_FUNDAMENTAL_MATRIX_CALCULATOR_WITH_EIGHT_POINTS_H_

#include <optional>

#include "core/geometry/structure_from_motion/normal_matrix_null_vector_calculator.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class FundamentalMatrixCalculatorWithEightPoints {
 public:
  using Points = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  static std::optional<Eigen::Matrix3d> Run(const Points& first_points,
                                            const Points& second_points);

  static constexpr Eigen::Index kMinPointCount_ = 8;

 private:
  static NormalMatrixNullVectorCalculator::NormalMatrix CalculateNormalMatrix(
      const Points& first_points, const Points& second_points);
  static Eigen::Matrix3d EnforceRankTwo(const Eigen::Matrix3d& matrix);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_FUNDAMENTAL_MATRIX_CALCULATOR_WITH_EIGHT_POINTS_H_
