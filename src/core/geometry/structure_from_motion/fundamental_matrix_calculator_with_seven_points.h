#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_FUNDAMENTAL_MATRIX_CALCULATOR_WITH_SEVEN_POINTS_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_FUNDAMENTAL_MATRIX_CALCULATOR_WITH_SEVEN_POINTS_H_

#include <vector>

#include "core/geometry/structure_from_motion/normal_matrix_null_vector_calculator.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class FundamentalMatrixCalculatorWithSevenPoints {
 public:
  static constexpr Eigen::Index kPointCount_ = 7;

  using Points = Eigen::Matrix<double, kPointCount_, 2>;

  static std::vector<Eigen::Matrix3d> Run(const Points& first_points, const Points& second_points);

 private:
  static constexpr double kMinLeadingCoefficient_ = 1e-12;
  static constexpr double kMaxImaginaryPart_ = 1e-9;

  using Constraints =
      Eigen::Matrix<double, kPointCount_, NormalMatrixNullVectorCalculator::kValueCount_>;

  static Constraints CalculateConstraints(const Eigen::Matrix<double, Eigen::Dynamic, 2>& first,
                                          const Eigen::Matrix<double, Eigen::Dynamic, 2>& second);
  static std::vector<double> SolveSingularMixtures(const Eigen::Matrix3d& first_basis,
                                                   const Eigen::Matrix3d& second_basis);
  static std::vector<double> SolveCubic(const Eigen::Vector4d& coefficients);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_FUNDAMENTAL_MATRIX_CALCULATOR_WITH_SEVEN_POINTS_H_
