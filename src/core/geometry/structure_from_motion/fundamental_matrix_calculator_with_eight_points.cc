#include "core/geometry/structure_from_motion/fundamental_matrix_calculator_with_eight_points.h"

#include <cmath>

#include "core/geometry/structure_from_motion/epipolar_constraint_calculator.h"
#include "core/geometry/structure_from_motion/image_point_normalization_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Matrix3d> FundamentalMatrixCalculatorWithEightPoints::Run(
    const Points& first_points, const Points& second_points) {
  if (first_points.rows() != second_points.rows() || first_points.rows() < kMinPointCount_) {
    return std::nullopt;
  }
  const NormalizedImagePoints first = ImagePointNormalizationCalculator::Run(first_points);
  const NormalizedImagePoints second = ImagePointNormalizationCalculator::Run(second_points);
  const std::optional<Eigen::Matrix3d> normalized =
      NormalMatrixNullVectorCalculator::Run(CalculateNormalMatrix(first.points(), second.points()));
  if (!normalized) {
    return std::nullopt;
  }
  const Eigen::Matrix3d fundamental = second.normalized_from_image().transpose() *
                                      EnforceRankTwo(*normalized) * first.normalized_from_image();
  const double norm = fundamental.norm();
  if (!(norm > 0.0) || !std::isfinite(norm)) {
    return std::nullopt;
  }
  return fundamental / norm;
}

NormalMatrixNullVectorCalculator::NormalMatrix
FundamentalMatrixCalculatorWithEightPoints::CalculateNormalMatrix(const Points& first_points,
                                                                  const Points& second_points) {
  NormalMatrixNullVectorCalculator::NormalMatrix normal =
      NormalMatrixNullVectorCalculator::NormalMatrix::Zero();
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    normal.selfadjointView<Eigen::Lower>().rankUpdate(EpipolarConstraintCalculator::Run(
        first_points.row(point).transpose(), second_points.row(point).transpose()));
  }
  return normal;
}

Eigen::Matrix3d FundamentalMatrixCalculatorWithEightPoints::EnforceRankTwo(
    const Eigen::Matrix3d& matrix) {
  const Eigen::JacobiSVD<Eigen::Matrix3d> decomposition(matrix,
                                                        Eigen::ComputeFullU | Eigen::ComputeFullV);
  Eigen::Vector3d singular_values = decomposition.singularValues();
  singular_values(2) = 0.0;
  return decomposition.matrixU() * singular_values.asDiagonal() *
         decomposition.matrixV().transpose();
}

}  // namespace phase::core::geometry
