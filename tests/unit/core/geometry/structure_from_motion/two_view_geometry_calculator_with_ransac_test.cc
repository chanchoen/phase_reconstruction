#include "core/geometry/structure_from_motion/two_view_geometry_calculator_with_ransac.h"

#include <gtest/gtest.h>

#include <algorithm>

#include "core/geometry/structure_from_motion/two_view_test_support.h"

namespace phase::core::geometry {

TEST(TwoViewGeometryCalculatorWithRansacTest, FindsTheEpipolarGeometryAmongOutliers) {
  test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(200, false, 21);
  test_support::ReplaceWithOutliers(140, 22, &points);
  const TwoViewGeometry geometry =
      TwoViewGeometryCalculatorWithRansac::Run(points.first, points.second, 1);

  EXPECT_EQ(geometry.configuration(), domain::sfm::TwoViewConfiguration::kUncalibrated);
  ASSERT_EQ(geometry.is_inlier().size(), 200u);
  EXPECT_EQ(std::count(geometry.is_inlier().begin(), geometry.is_inlier().begin() + 140, 1), 140);
  EXPECT_LT(std::count(geometry.is_inlier().begin() + 140, geometry.is_inlier().end(), 1), 12);
  EXPECT_EQ(geometry.inlier_count(),
            static_cast<std::size_t>(
                std::count(geometry.is_inlier().begin(), geometry.is_inlier().end(), 1)));
  for (Eigen::Index point = 0; point < 140; ++point) {
    EXPECT_LT(test_support::EpipolarResidual(geometry.fundamental(), points, point), 1e-3);
  }
}

TEST(TwoViewGeometryCalculatorWithRansacTest, CallsAPlaneSceneAPlane) {
  test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(150, true, 31);
  test_support::ReplaceWithOutliers(120, 32, &points);
  const TwoViewGeometry geometry =
      TwoViewGeometryCalculatorWithRansac::Run(points.first, points.second, 2);

  EXPECT_EQ(geometry.configuration(), domain::sfm::TwoViewConfiguration::kPlanarOrPanoramic);
  EXPECT_GE(geometry.inlier_count(), 120u);
  const Eigen::Vector3d mapped =
      geometry.homography() * Eigen::Vector3d(points.first(0, 0), points.first(0, 1), 1.0);
  EXPECT_NEAR(mapped.x() / mapped.z(), points.second(0, 0), 1e-3);
  EXPECT_NEAR(mapped.y() / mapped.z(), points.second(0, 1), 1e-3);
}

TEST(TwoViewGeometryCalculatorWithRansacTest, IsDegenerateWithTooFewOrUnrelatedPoints) {
  const test_support::TwoViewPoints few = test_support::MakeTwoViewPoints(14, false, 41);
  EXPECT_EQ(TwoViewGeometryCalculatorWithRansac::Run(few.first, few.second, 3).configuration(),
            domain::sfm::TwoViewConfiguration::kDegenerate);
  test_support::TwoViewPoints unrelated = test_support::MakeTwoViewPoints(20, false, 42);
  test_support::ReplaceWithOutliers(0, 43, &unrelated);
  const TwoViewGeometry geometry =
      TwoViewGeometryCalculatorWithRansac::Run(unrelated.first, unrelated.second, 3);
  EXPECT_EQ(geometry.configuration(), domain::sfm::TwoViewConfiguration::kDegenerate);
  EXPECT_EQ(geometry.inlier_count(), 0u);
  EXPECT_EQ(geometry.is_inlier().size(), 20u);
}

TEST(TwoViewGeometryCalculatorWithRansacTest, RepeatsItsResultForTheSameSeed) {
  test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(120, false, 51);
  test_support::ReplaceWithOutliers(90, 52, &points);
  const TwoViewGeometry first =
      TwoViewGeometryCalculatorWithRansac::Run(points.first, points.second, 7);
  const TwoViewGeometry second =
      TwoViewGeometryCalculatorWithRansac::Run(points.first, points.second, 7);
  EXPECT_EQ(first.is_inlier(), second.is_inlier());
  EXPECT_TRUE(first.fundamental() == second.fundamental());
}

TEST(TwoViewGeometryTest, KeepsTheFieldsItIsGiven) {
  TwoViewGeometry geometry;
  EXPECT_EQ(geometry.configuration(), domain::sfm::TwoViewConfiguration::kDegenerate);
  geometry.set_configuration(domain::sfm::TwoViewConfiguration::kUncalibrated);
  geometry.set_fundamental(Eigen::Matrix3d::Identity());
  geometry.set_homography(2.0 * Eigen::Matrix3d::Identity());
  geometry.set_is_inlier({1, 0});
  geometry.set_inlier_count(1);
  EXPECT_EQ(geometry.configuration(), domain::sfm::TwoViewConfiguration::kUncalibrated);
  EXPECT_EQ(geometry.fundamental()(0, 0), 1.0);
  EXPECT_EQ(geometry.homography()(0, 0), 2.0);
  EXPECT_EQ(geometry.is_inlier().size(), 2u);
  EXPECT_EQ(geometry.inlier_count(), 1u);
}

}  // namespace phase::core::geometry
