#include "core/geometry/structure_from_motion/fundamental_matrix_calculator_with_eight_points.h"

#include <gtest/gtest.h>

#include <optional>

#include "core/geometry/structure_from_motion/two_view_test_support.h"

namespace phase::core::geometry {

TEST(FundamentalMatrixCalculatorWithEightPointsTest, FitsASingularMatrixToExactPoints) {
  const test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(30, false, 5);
  const std::optional<Eigen::Matrix3d> fundamental =
      FundamentalMatrixCalculatorWithEightPoints::Run(points.first, points.second);
  ASSERT_TRUE(fundamental.has_value());
  EXPECT_NEAR(fundamental->norm(), 1.0, 1e-9);
  EXPECT_NEAR(fundamental->determinant(), 0.0, 1e-9);
  for (Eigen::Index point = 0; point < points.first.rows(); ++point) {
    EXPECT_LT(test_support::EpipolarResidual(*fundamental, points, point), 1e-6);
  }
}

TEST(FundamentalMatrixCalculatorWithEightPointsTest, NeedsEightMatchingRows) {
  const test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(10, false, 5);
  EXPECT_FALSE(FundamentalMatrixCalculatorWithEightPoints::Run(points.first.topRows(7),
                                                               points.second.topRows(7))
                   .has_value());
  EXPECT_FALSE(
      FundamentalMatrixCalculatorWithEightPoints::Run(points.first, points.second.topRows(9))
          .has_value());
}

}  // namespace phase::core::geometry
