#include "infrastructure/splat/preparation/splat_tile_contribution_calculator.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::splat {

struct SplatTileContributionCalculatorTest {
  static constexpr int kTileSize_ = 16;
  static constexpr float kMinAlpha_ = 1.0f / 255.0f;
};

static GpuSplat RoundSplat(float mean_x, float mean_y, float sigma, float opacity, int max_x,
                           int max_y) {
  GpuSplat splat{};
  splat.mean_x = mean_x;
  splat.mean_y = mean_y;
  splat.conic_a = 1.0f / (sigma * sigma);
  splat.conic_b = 0.0f;
  splat.conic_c = 1.0f / (sigma * sigma);
  splat.opacity = opacity;
  splat.pixel_min_x = 0;
  splat.pixel_min_y = 0;
  splat.pixel_max_x = max_x;
  splat.pixel_max_y = max_y;
  return splat;
}

TEST(SplatTileContributionCalculator, ATileUnderTheSplatIsReached) {
  const GpuSplat splat = RoundSplat(8.0f, 8.0f, 2.0f, 0.5f, 16, 16);
  EXPECT_TRUE(SplatTileContributionCalculator::Run(
      splat, 0, 0, SplatTileContributionCalculatorTest::kTileSize_,
      SplatTileContributionCalculatorTest::kMinAlpha_));
}

TEST(SplatTileContributionCalculator, ATileOutsideThePixelBoundsIsNotReached) {
  const GpuSplat splat = RoundSplat(8.0f, 8.0f, 2.0f, 0.5f, 16, 16);
  EXPECT_FALSE(SplatTileContributionCalculator::Run(
      splat, 1, 0, SplatTileContributionCalculatorTest::kTileSize_,
      SplatTileContributionCalculatorTest::kMinAlpha_));
  EXPECT_FALSE(SplatTileContributionCalculator::IsWithinLimit(
      splat, 1, 0, SplatTileContributionCalculatorTest::kTileSize_, 1000.0f));
}

TEST(SplatTileContributionCalculator, ATileWhereTheSplatFadesBelowTheMinimumAlphaIsNotReached) {
  const GpuSplat splat = RoundSplat(8.0f, 8.0f, 1.0f, 0.5f, 48, 16);
  const float limit = SplatTileContributionCalculator::ExponentLimit(
      splat, SplatTileContributionCalculatorTest::kMinAlpha_);
  EXPECT_TRUE(SplatTileContributionCalculator::IsWithinLimit(
      splat, 0, 0, SplatTileContributionCalculatorTest::kTileSize_, limit));
  EXPECT_FALSE(SplatTileContributionCalculator::Run(
      splat, 1, 0, SplatTileContributionCalculatorTest::kTileSize_,
      SplatTileContributionCalculatorTest::kMinAlpha_))
      << "8.5 sigma away the alpha is far below 1/255";
  EXPECT_FALSE(SplatTileContributionCalculator::IsWithinLimit(
      splat, 1, 0, SplatTileContributionCalculatorTest::kTileSize_, limit));
}

TEST(SplatTileContributionCalculator, ASplatFainterThanTheMinimumAlphaCannotContribute) {
  EXPECT_TRUE(SplatTileContributionCalculator::CanContribute(
      RoundSplat(8.0f, 8.0f, 2.0f, 0.5f, 16, 16), SplatTileContributionCalculatorTest::kMinAlpha_));
  EXPECT_FALSE(SplatTileContributionCalculator::CanContribute(
      RoundSplat(8.0f, 8.0f, 2.0f, 0.001f, 16, 16),
      SplatTileContributionCalculatorTest::kMinAlpha_));
}

}  // namespace phase::infrastructure::splat
