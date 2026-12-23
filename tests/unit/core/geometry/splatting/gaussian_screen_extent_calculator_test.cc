#include "core/geometry/splatting/gaussian_screen_extent_calculator.h"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

struct GaussianScreenExtentCalculatorTest {
  static constexpr int kWidth_ = 100;
  static constexpr int kHeight_ = 60;
};

TEST(GaussianScreenExtentCalculator, FullyInsideGaussianCoversExpectedPixelsAndTiles) {
  const domain::splat::GaussianScreenExtent extent = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(40.0f, 30.5f), 10.0f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_);
  ASSERT_TRUE(extent.is_visible());
  EXPECT_EQ(extent.pixel_min(), Eigen::Vector2i(30, 20));
  EXPECT_EQ(extent.pixel_max(), Eigen::Vector2i(50, 41));
  EXPECT_EQ(extent.tile_min(), Eigen::Vector2i(1, 1));
  EXPECT_EQ(extent.tile_max(), Eigen::Vector2i(4, 3));
}

TEST(GaussianScreenExtentCalculator, FractionalBoundsRoundOutward) {
  const domain::splat::GaussianScreenExtent extent = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(20.3f, 20.7f), 2.5f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_);
  ASSERT_TRUE(extent.is_visible());
  EXPECT_EQ(extent.pixel_min(), Eigen::Vector2i(17, 18));
  EXPECT_EQ(extent.pixel_max(), Eigen::Vector2i(23, 24));
}

TEST(GaussianScreenExtentCalculator, ClampsToImageBorders) {
  const domain::splat::GaussianScreenExtent top_left = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(3.0f, -4.0f), 8.0f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_);
  ASSERT_TRUE(top_left.is_visible());
  EXPECT_EQ(top_left.pixel_min(), Eigen::Vector2i(0, 0));
  EXPECT_EQ(top_left.pixel_max(), Eigen::Vector2i(11, 4));
  EXPECT_EQ(top_left.tile_min(), Eigen::Vector2i(0, 0));
  EXPECT_EQ(top_left.tile_max(), Eigen::Vector2i(1, 1));

  const domain::splat::GaussianScreenExtent bottom_right = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(98.0f, 59.0f), 20.0f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_);
  ASSERT_TRUE(bottom_right.is_visible());
  EXPECT_EQ(bottom_right.pixel_min(), Eigen::Vector2i(78, 39));
  EXPECT_EQ(bottom_right.pixel_max(),
            Eigen::Vector2i(GaussianScreenExtentCalculatorTest::kWidth_,
                            GaussianScreenExtentCalculatorTest::kHeight_));
  EXPECT_EQ(bottom_right.tile_min(), Eigen::Vector2i(4, 2));
  EXPECT_EQ(bottom_right.tile_max(), Eigen::Vector2i(7, 4));
}

TEST(GaussianScreenExtentCalculator, HugeGaussianCoversWholeImage) {
  const domain::splat::GaussianScreenExtent extent = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(50.0f, 30.0f), 1e9f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_);
  ASSERT_TRUE(extent.is_visible());
  EXPECT_EQ(extent.pixel_min(), Eigen::Vector2i(0, 0));
  EXPECT_EQ(extent.pixel_max(), Eigen::Vector2i(GaussianScreenExtentCalculatorTest::kWidth_,
                                                GaussianScreenExtentCalculatorTest::kHeight_));
  EXPECT_EQ(extent.tile_min(), Eigen::Vector2i(0, 0));
  EXPECT_EQ(extent.tile_max(), Eigen::Vector2i(7, 4));
}

TEST(GaussianScreenExtentCalculator, TileIndicesFollowTileBoundaries) {
  const domain::splat::GaussianScreenExtent touching_boundary = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(24.0f, 24.0f), 8.0f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_);
  ASSERT_TRUE(touching_boundary.is_visible());
  EXPECT_EQ(touching_boundary.pixel_min(), Eigen::Vector2i(16, 16));
  EXPECT_EQ(touching_boundary.pixel_max(), Eigen::Vector2i(32, 32));
  EXPECT_EQ(touching_boundary.tile_min(), Eigen::Vector2i(1, 1));
  EXPECT_EQ(touching_boundary.tile_max(), Eigen::Vector2i(2, 2));

  const domain::splat::GaussianScreenExtent custom_tile = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(24.0f, 24.0f), 8.0f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_, 8);
  EXPECT_EQ(custom_tile.tile_min(), Eigen::Vector2i(2, 2));
  EXPECT_EQ(custom_tile.tile_max(), Eigen::Vector2i(4, 4));
}

TEST(GaussianScreenExtentCalculator, OffScreenGaussiansAreInvisible) {
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(Eigen::Vector2f(-20.0f, 30.0f), 10.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(Eigen::Vector2f(50.0f, -10.0f), 10.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(Eigen::Vector2f(110.0f, 30.0f), 10.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(Eigen::Vector2f(50.0f, 70.0f), 10.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  const domain::splat::GaussianScreenExtent invisible = GaussianScreenExtentCalculator::Run(
      Eigen::Vector2f(-20.0f, 30.0f), 10.0f, GaussianScreenExtentCalculatorTest::kWidth_,
      GaussianScreenExtentCalculatorTest::kHeight_);
  EXPECT_EQ(invisible.tile_min(), invisible.tile_max());
}

TEST(GaussianScreenExtentCalculator, GaussianTouchingBorderOnlyIsInvisible) {
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(Eigen::Vector2f(-10.0f, 30.0f), 10.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_TRUE(GaussianScreenExtentCalculator::Run(Eigen::Vector2f(-9.9f, 30.0f), 10.0f,
                                                  GaussianScreenExtentCalculatorTest::kWidth_,
                                                  GaussianScreenExtentCalculatorTest::kHeight_)
                  .is_visible());
}

TEST(GaussianScreenExtentCalculator, DegenerateInputIsInvisible) {
  const Eigen::Vector2f center(50.0f, 30.0f);
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(center, 0.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(center, -3.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(center, std::numeric_limits<float>::quiet_NaN(),
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(
                   Eigen::Vector2f(std::numeric_limits<float>::infinity(), 30.0f), 5.0f,
                   GaussianScreenExtentCalculatorTest::kWidth_,
                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
  EXPECT_FALSE(GaussianScreenExtentCalculator::Run(center, 5.0f, 0,
                                                   GaussianScreenExtentCalculatorTest::kHeight_)
                   .is_visible());
}

TEST(GaussianScreenExtentCalculator, RejectsNonPositiveTileSize) {
  EXPECT_THROW(GaussianScreenExtentCalculator::Run(Eigen::Vector2f(50.0f, 30.0f), 5.0f,
                                                   GaussianScreenExtentCalculatorTest::kWidth_,
                                                   GaussianScreenExtentCalculatorTest::kHeight_, 0),
               std::invalid_argument);
}

}  // namespace phase::core::geometry
