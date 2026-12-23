#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_ESSENTIAL_MATRIX_CALCULATOR_WITH_FIVE_POINTS_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_ESSENTIAL_MATRIX_CALCULATOR_WITH_FIVE_POINTS_H_

#include <array>
#include <optional>
#include <vector>

#include "core/geometry/structure_from_motion/normal_matrix_null_vector_calculator.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class EssentialMatrixCalculatorWithFivePoints {
 public:
  static constexpr Eigen::Index kPointCount_ = 5;

  using Points = Eigen::Matrix<double, kPointCount_, 2>;

  static std::vector<Eigen::Matrix3d> Run(const Points& first_points, const Points& second_points);

 private:
  static constexpr Eigen::Index kBasisCount_ = 4;
  static constexpr Eigen::Index kLinearTermCount_ = 4;
  static constexpr Eigen::Index kQuadraticTermCount_ = 10;
  static constexpr Eigen::Index kCubicTermCount_ = 20;
  static constexpr Eigen::Index kConstraintCount_ = 10;
  static constexpr Eigen::Index kXSquaredTerm_ = 0;
  static constexpr Eigen::Index kXyTerm_ = 1;
  static constexpr Eigen::Index kXzTerm_ = 2;
  static constexpr Eigen::Index kXTerm_ = 6;
  static constexpr Eigen::Index kYTerm_ = 7;
  static constexpr Eigen::Index kZTerm_ = 8;
  static constexpr Eigen::Index kUnitTerm_ = 9;
  static constexpr double kMaxImaginaryPart_ = 1e-9;
  static constexpr double kMinHomogeneousScale_ = 1e-12;

  using Linear = Eigen::Matrix<double, kLinearTermCount_, 1>;
  using Quadratic = Eigen::Matrix<double, kQuadraticTermCount_, 1>;
  using Cubic = Eigen::Matrix<double, kCubicTermCount_, 1>;
  using Basis = std::array<Eigen::Matrix3d, kBasisCount_>;
  using Constraints = Eigen::Matrix<double, kConstraintCount_, kCubicTermCount_>;
  using ActionMatrix = Eigen::Matrix<double, kConstraintCount_, kConstraintCount_>;

  static Basis CalculateNullSpace(const Points& first_points, const Points& second_points);
  static Constraints CalculateConstraints(const Basis& basis);
  static Linear CalculateEntryPolynomial(const Basis& basis, Eigen::Index row, Eigen::Index column);
  static Quadratic Multiply(const Linear& first, const Linear& second);
  static Cubic Multiply(const Quadratic& quadratic, const Linear& linear);
  static std::optional<ActionMatrix> CalculateActionMatrix(const Constraints& constraints);
  static std::vector<Eigen::Matrix3d> CalculateSolutions(const ActionMatrix& action,
                                                         const Basis& basis);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_ESSENTIAL_MATRIX_CALCULATOR_WITH_FIVE_POINTS_H_
