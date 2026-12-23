#include "core/geometry/structure_from_motion/normal_matrix_null_vector_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <optional>

namespace phase::core::geometry {

TEST(NormalMatrixNullVectorCalculatorTest, FindsTheMatrixOrthogonalToEveryRow) {
  Eigen::Matrix3d expected;
  expected << 1.0, 2.0, 0.0, -1.0, 0.5, 3.0, 0.0, 1.0, 1.0;
  expected.normalize();
  const Eigen::Matrix<double, 3, 3, Eigen::RowMajor> row_major = expected;
  const Eigen::Map<const NormalMatrixNullVectorCalculator::Values> values(row_major.data());
  NormalMatrixNullVectorCalculator::NormalMatrix normal =
      NormalMatrixNullVectorCalculator::NormalMatrix::Zero();
  for (int sample = 0; sample < 20; ++sample) {
    NormalMatrixNullVectorCalculator::Values row =
        NormalMatrixNullVectorCalculator::Values::Random();
    row -= row.dot(values) * values;
    normal.selfadjointView<Eigen::Lower>().rankUpdate(row);
  }

  const std::optional<Eigen::Matrix3d> solution = NormalMatrixNullVectorCalculator::Run(normal);

  ASSERT_TRUE(solution.has_value());
  EXPECT_NEAR(std::abs(solution->cwiseProduct(expected).sum()), 1.0, 1e-9);
}

}  // namespace phase::core::geometry
