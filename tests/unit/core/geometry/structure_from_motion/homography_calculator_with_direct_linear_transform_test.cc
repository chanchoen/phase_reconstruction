#include "core/geometry/structure_from_motion/homography_calculator_with_direct_linear_transform.h"

#include <gtest/gtest.h>

#include <optional>

#include "core/geometry/structure_from_motion/two_view_test_support.h"

namespace phase::core::geometry {

TEST(HomographyCalculatorWithDirectLinearTransformTest, MapsThePointsOfAPlane) {
  const test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(25, true, 8);
  for (const Eigen::Index used_count : {Eigen::Index{4}, Eigen::Index{25}}) {
    const std::optional<Eigen::Matrix3d> homography =
        HomographyCalculatorWithDirectLinearTransform::Run(points.first.topRows(used_count),
                                                           points.second.topRows(used_count));
    ASSERT_TRUE(homography.has_value());
    for (Eigen::Index point = 0; point < points.first.rows(); ++point) {
      const Eigen::Vector3d mapped =
          *homography * Eigen::Vector3d(points.first(point, 0), points.first(point, 1), 1.0);
      EXPECT_NEAR(mapped.x() / mapped.z(), points.second(point, 0), 1e-6);
      EXPECT_NEAR(mapped.y() / mapped.z(), points.second(point, 1), 1e-6);
    }
  }
}

TEST(HomographyCalculatorWithDirectLinearTransformTest, NeedsFourMatchingRows) {
  const test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(6, true, 8);
  EXPECT_FALSE(HomographyCalculatorWithDirectLinearTransform::Run(points.first.topRows(3),
                                                                  points.second.topRows(3))
                   .has_value());
  EXPECT_FALSE(
      HomographyCalculatorWithDirectLinearTransform::Run(points.first, points.second.topRows(5))
          .has_value());
}

TEST(HomographyCalculatorWithDirectLinearTransformTest, RejectsCoincidentPoints) {
  const Eigen::Matrix<double, Eigen::Dynamic, 2> points =
      Eigen::Matrix<double, Eigen::Dynamic, 2>::Constant(5, 2, 3.0);
  EXPECT_FALSE(HomographyCalculatorWithDirectLinearTransform::Run(points, points).has_value());
}

}  // namespace phase::core::geometry
