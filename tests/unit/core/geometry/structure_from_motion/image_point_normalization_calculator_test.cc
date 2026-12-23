#include "core/geometry/structure_from_motion/image_point_normalization_calculator.h"

#include <gtest/gtest.h>

#include <cmath>

namespace phase::core::geometry {

TEST(ImagePointNormalizationCalculatorTest, CentersThePointsAtMeanDistanceRootTwo) {
  NormalizedImagePoints::Points points(4, 2);
  points << 100.0, 200.0, 300.0, 200.0, 100.0, 600.0, 300.0, 600.0;
  const NormalizedImagePoints normalized = ImagePointNormalizationCalculator::Run(points);
  ASSERT_EQ(normalized.points().rows(), 4);
  EXPECT_NEAR(normalized.points().colwise().mean().norm(), 0.0, 1e-12);
  EXPECT_NEAR(normalized.points().rowwise().norm().mean(), std::sqrt(2.0), 1e-12);
  const Eigen::Vector3d mapped =
      normalized.normalized_from_image() * Eigen::Vector3d(points(2, 0), points(2, 1), 1.0);
  EXPECT_NEAR(mapped.x(), normalized.points()(2, 0), 1e-12);
  EXPECT_NEAR(mapped.y(), normalized.points()(2, 1), 1e-12);
}

TEST(ImagePointNormalizationCalculatorTest, KeepsCoincidentPointsAtTheOrigin) {
  NormalizedImagePoints::Points points = NormalizedImagePoints::Points::Constant(3, 2, 5.0);
  const NormalizedImagePoints normalized = ImagePointNormalizationCalculator::Run(points);
  EXPECT_TRUE(normalized.points().isZero());
  EXPECT_TRUE(ImagePointNormalizationCalculator::Run(NormalizedImagePoints::Points(0, 2))
                  .normalized_from_image()
                  .isIdentity());
}

TEST(NormalizedImagePointsTest, KeepsTheFieldsItIsGiven) {
  NormalizedImagePoints normalized;
  normalized.set_points(NormalizedImagePoints::Points::Ones(2, 2));
  normalized.set_normalized_from_image(2.0 * Eigen::Matrix3d::Identity());
  EXPECT_EQ(normalized.points().rows(), 2);
  EXPECT_EQ(normalized.normalized_from_image()(1, 1), 2.0);
}

}  // namespace phase::core::geometry
