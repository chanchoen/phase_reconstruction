#include "core/geometry/structure_from_motion/epipolar_constraint_calculator.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(EpipolarConstraintCalculatorTest, TheRowTimesTheMatrixValuesIsTheEpipolarResidual) {
  Eigen::Matrix3d matrix;
  matrix << 0.1, -0.2, 0.3, 0.4, 0.5, -0.6, 0.7, 0.8, 0.9;
  const Eigen::Vector2d first(0.25, -0.5);
  const Eigen::Vector2d second(-0.75, 0.125);

  const NormalMatrixNullVectorCalculator::Values row =
      EpipolarConstraintCalculator::Run(first, second);

  const Eigen::Matrix<double, 3, 3, Eigen::RowMajor> row_major = matrix;
  const Eigen::Map<const NormalMatrixNullVectorCalculator::Values> values(row_major.data());
  EXPECT_NEAR(row.dot(values), second.homogeneous().dot(matrix * first.homogeneous()), 1e-15);
}

}  // namespace phase::core::geometry
