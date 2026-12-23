#include "core/geometry/structure_from_motion/sampson_distance_calculator.h"

#include <gtest/gtest.h>

#include <cmath>

namespace phase::core::geometry {

static Eigen::Matrix3d PureSidewaysMotion() {
  Eigen::Matrix3d essential;
  essential << 0.0, 0.0, 0.0, 0.0, 0.0, -1.0, 0.0, 1.0, 0.0;
  return essential;
}

TEST(SampsonDistanceTest, ADefaultDistanceIsDegenerate) {
  const SampsonDistance distance;
  EXPECT_TRUE(distance.IsDegenerate());
  EXPECT_EQ(distance.SquaredDistance(), 0.0);
}

TEST(SampsonDistanceTest, ClampsTheGradientNormOfTheSquaredAndSignedDistance) {
  SampsonDistance distance;
  distance.set_epipolar(-2.0);
  distance.set_squared_gradient_norm(4.0);
  EXPECT_FALSE(distance.IsDegenerate());
  EXPECT_DOUBLE_EQ(distance.SquaredDistance(), 1.0);
  EXPECT_DOUBLE_EQ(distance.SignedDistance(), -1.0);
}

TEST(SampsonDistanceCalculatorTest, PointsOnTheirEpipolarLinesHaveNoDistance) {
  const SampsonDistance distance = SampsonDistanceCalculator::Run(
      PureSidewaysMotion(), Eigen::Vector2d(0.3, 0.2), Eigen::Vector2d(-0.4, 0.2));
  EXPECT_NEAR(distance.SquaredDistance(), 0.0, 1e-24);
}

TEST(SampsonDistanceCalculatorTest, MeasuresTheOffsetFromTheEpipolarLine) {
  const SampsonDistance distance = SampsonDistanceCalculator::Run(
      PureSidewaysMotion(), Eigen::Vector2d(0.0, 0.0), Eigen::Vector2d(0.0, 0.1));
  EXPECT_DOUBLE_EQ(distance.epipolar(), -0.1);
  EXPECT_DOUBLE_EQ(distance.squared_gradient_norm(), 2.0);
  EXPECT_NEAR(distance.SignedDistance(), -0.1 / std::sqrt(2.0), 1e-15);
}

}  // namespace phase::core::geometry
