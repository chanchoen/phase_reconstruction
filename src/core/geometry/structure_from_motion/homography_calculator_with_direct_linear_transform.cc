#include "core/geometry/structure_from_motion/homography_calculator_with_direct_linear_transform.h"

#include <cmath>

#include "core/geometry/structure_from_motion/image_point_normalization_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Matrix3d> HomographyCalculatorWithDirectLinearTransform::Run(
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
  const Eigen::Matrix3d homography =
      second.normalized_from_image().inverse() * *normalized * first.normalized_from_image();
  const double norm = homography.norm();
  if (!(norm > 0.0) || !std::isfinite(norm) ||
      std::abs((homography / norm).determinant()) < kMinDeterminant_) {
    return std::nullopt;
  }
  return homography / norm;
}

NormalMatrixNullVectorCalculator::NormalMatrix
HomographyCalculatorWithDirectLinearTransform::CalculateNormalMatrix(const Points& first_points,
                                                                     const Points& second_points) {
  NormalMatrixNullVectorCalculator::NormalMatrix normal =
      NormalMatrixNullVectorCalculator::NormalMatrix::Zero();
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    const double first_x = first_points(point, 0);
    const double first_y = first_points(point, 1);
    const double second_x = second_points(point, 0);
    const double second_y = second_points(point, 1);
    NormalMatrixNullVectorCalculator::Values x_constraint;
    x_constraint << -first_x, -first_y, -1.0, 0.0, 0.0, 0.0, second_x * first_x, second_x * first_y,
        second_x;
    NormalMatrixNullVectorCalculator::Values y_constraint;
    y_constraint << 0.0, 0.0, 0.0, -first_x, -first_y, -1.0, second_y * first_x, second_y * first_y,
        second_y;
    normal.selfadjointView<Eigen::Lower>().rankUpdate(x_constraint);
    normal.selfadjointView<Eigen::Lower>().rankUpdate(y_constraint);
  }
  return normal;
}

}  // namespace phase::core::geometry
