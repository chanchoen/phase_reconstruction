#include "domain/geometry/bounds.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace phase::domain::geometry {

TEST(BoundsTest, StartsWithBothCornersAtTheOrigin) {
  const Bounds bounds;
  EXPECT_TRUE(bounds.min().isZero());
  EXPECT_TRUE(bounds.max().isZero());
}

TEST(BoundsTest, KeepsTheCornersItIsGiven) {
  Bounds bounds;
  bounds.set_min(Eigen::Vector3f(-1.0f, -2.0f, -3.0f));
  bounds.set_max(Eigen::Vector3f(4.0f, 5.0f, 6.0f));
  EXPECT_EQ(bounds.min(), Eigen::Vector3f(-1.0f, -2.0f, -3.0f));
  EXPECT_EQ(bounds.max(), Eigen::Vector3f(4.0f, 5.0f, 6.0f));
}

TEST(BoundsTest, EditsTheCornersInPlace) {
  Bounds bounds;
  bounds.min().x() = -2.0f;
  bounds.max().z() = 3.0f;
  EXPECT_EQ(bounds.min(), Eigen::Vector3f(-2.0f, 0.0f, 0.0f));
  EXPECT_EQ(bounds.max(), Eigen::Vector3f(0.0f, 0.0f, 3.0f));
}

TEST(BoundsTest, CenterAndExtentFollowTheCorners) {
  Bounds bounds;
  bounds.set_min(Eigen::Vector3f(-1.0f, 0.0f, 2.0f));
  bounds.set_max(Eigen::Vector3f(3.0f, 2.0f, 2.0f));
  EXPECT_TRUE(bounds.IsValid());
  EXPECT_EQ(bounds.Center(), Eigen::Vector3f(1.0f, 1.0f, 2.0f));
  EXPECT_EQ(bounds.Extent(), Eigen::Vector3f(4.0f, 2.0f, 0.0f));
}

TEST(BoundsTest, RejectsInvertedOrNonFiniteCorners) {
  EXPECT_TRUE(Bounds{}.IsValid());
  Bounds inverted;
  inverted.min().x() = 1.0f;
  EXPECT_FALSE(inverted.IsValid());
  Bounds not_finite;
  not_finite.max().z() = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(not_finite.IsValid());
}

TEST(BoundsTest, VolumeIsTheExtentProductWithInvertedAxesCountedAsEmpty) {
  Bounds bounds;
  bounds.set_min(Eigen::Vector3f(-1.0f, 0.0f, 1.0f));
  bounds.set_max(Eigen::Vector3f(1.0f, 3.0f, 5.0f));
  EXPECT_EQ(bounds.Volume(), 24.0f);
  Bounds inverted = bounds;
  inverted.max().y() = -1.0f;
  EXPECT_EQ(inverted.Volume(), 0.0f);
  EXPECT_EQ(Bounds{}.Volume(), 0.0f);
}

TEST(BoundsTest, RadiusIsHalfTheDiagonal) {
  Bounds bounds;
  bounds.set_min(Eigen::Vector3f(-1.0f, -2.0f, 0.0f));
  bounds.set_max(Eigen::Vector3f(1.0f, 2.0f, 4.0f));
  EXPECT_FLOAT_EQ(bounds.Radius(), 0.5f * std::sqrt(4.0f + 16.0f + 16.0f));
  EXPECT_EQ(Bounds{}.Radius(), 0.0f);
}

TEST(BoundsTest, ACornersBitsPickTheHighSideOfEachAxis) {
  Bounds bounds;
  bounds.set_min(Eigen::Vector3f(-1.0f, -2.0f, -3.0f));
  bounds.set_max(Eigen::Vector3f(4.0f, 5.0f, 6.0f));
  EXPECT_EQ(bounds.Corner(0), bounds.min());
  EXPECT_EQ(bounds.Corner(1), Eigen::Vector3f(4.0f, -2.0f, -3.0f));
  EXPECT_EQ(bounds.Corner(2), Eigen::Vector3f(-1.0f, 5.0f, -3.0f));
  EXPECT_EQ(bounds.Corner(4), Eigen::Vector3f(-1.0f, -2.0f, 6.0f));
  EXPECT_EQ(bounds.Corner(Bounds::kCornerCount_ - 1), bounds.max());
}

}  // namespace phase::domain::geometry
