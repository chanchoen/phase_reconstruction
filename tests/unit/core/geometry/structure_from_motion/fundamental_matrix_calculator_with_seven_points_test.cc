#include "core/geometry/structure_from_motion/fundamental_matrix_calculator_with_seven_points.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <vector>

#include "core/geometry/structure_from_motion/two_view_test_support.h"

namespace phase::core::geometry {

TEST(FundamentalMatrixCalculatorWithSevenPointsTest, OneSolutionExplainsEveryCorrespondence) {
  const test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(40, false, 3);
  const std::vector<Eigen::Matrix3d> solutions = FundamentalMatrixCalculatorWithSevenPoints::Run(
      points.first.topRows<7>(), points.second.topRows<7>());
  ASSERT_FALSE(solutions.empty());
  ASSERT_LE(solutions.size(), 3u);
  double best_largest_residual = std::numeric_limits<double>::infinity();
  for (const auto& fundamental : solutions) {
    EXPECT_NEAR(fundamental.norm(), 1.0, 1e-9);
    EXPECT_NEAR(fundamental.determinant(), 0.0, 1e-9);
    double largest_residual = 0.0;
    for (Eigen::Index point = 0; point < points.first.rows(); ++point) {
      largest_residual =
          std::max(largest_residual, test_support::EpipolarResidual(fundamental, points, point));
    }
    best_largest_residual = std::min(best_largest_residual, largest_residual);
  }
  EXPECT_LT(best_largest_residual, 1e-6);
}

}  // namespace phase::core::geometry
