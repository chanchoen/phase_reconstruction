#include "test_support/cpu_reference/splat_pixel_alpha_calculator.h"

#include <gtest/gtest.h>
#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"

namespace phase::core::geometry {

static domain::splat::ProjectedSplat MakeSplat(float opacity) {
  domain::splat::ProjectedSplat splat;
  splat.set_mean_pixel(Eigen::Vector2f(10.0f, 5.0f));
  splat.set_conic(Eigen::Vector3f(0.5f, 0.1f, 0.25f));
  splat.set_opacity(opacity);
  splat.set_is_visible(true);
  return splat;
}

TEST(SplatPixelAlphaCalculator, EvaluatesConicFalloff) {
  const domain::splat::RenderSettings settings;
  const SplatPixelAlpha result =
      SplatPixelAlphaCalculator::Run(MakeSplat(0.8f), Eigen::Vector2f(11.5f, 3.5f), settings);
  const float dx = 1.5f;
  const float dy = -1.5f;
  const float exponent = 0.5f * dx * dx + 2.0f * 0.1f * dx * dy + 0.25f * dy * dy;
  EXPECT_FLOAT_EQ(result.offset.x(), dx);
  EXPECT_FLOAT_EQ(result.offset.y(), dy);
  EXPECT_FLOAT_EQ(result.falloff, std::exp(-0.5f * exponent));
  EXPECT_FLOAT_EQ(result.alpha, 0.8f * std::exp(-0.5f * exponent));
  EXPECT_FALSE(result.is_clamped);
  EXPECT_TRUE(result.is_contributing);
}

TEST(SplatPixelAlphaCalculator, ClampsToMaximumAlpha) {
  const domain::splat::RenderSettings settings;
  const SplatPixelAlpha result =
      SplatPixelAlphaCalculator::Run(MakeSplat(1.0f), Eigen::Vector2f(10.0f, 5.0f), settings);
  EXPECT_TRUE(result.is_clamped);
  EXPECT_EQ(result.alpha, settings.max_alpha());
  EXPECT_TRUE(result.is_contributing);
}

TEST(SplatPixelAlphaCalculator, FlagsAlphaBelowMinimum) {
  domain::splat::RenderSettings settings;
  const SplatPixelAlpha faint =
      SplatPixelAlphaCalculator::Run(MakeSplat(0.8f), Eigen::Vector2f(18.0f, 5.0f), settings);
  EXPECT_GT(faint.alpha, 0.0f);
  EXPECT_LT(faint.alpha, settings.min_alpha());
  EXPECT_FALSE(faint.is_contributing);
  settings.set_min_alpha(0.0f);
  EXPECT_TRUE(
      SplatPixelAlphaCalculator::Run(MakeSplat(0.8f), Eigen::Vector2f(18.0f, 5.0f), settings)
          .is_contributing);
}

TEST(SplatPixelAlphaCalculator, ScalarFormMatchesTheProjectedSplatFormBitForBit) {
  const domain::splat::RenderSettings settings;
  const domain::splat::ProjectedSplat splat = MakeSplat(0.8f);
  for (const Eigen::Vector2f pixel_center :
       {Eigen::Vector2f(11.5f, 3.5f), Eigen::Vector2f(10.0f, 5.0f), Eigen::Vector2f(18.0f, 5.0f),
        Eigen::Vector2f(7.25f, 9.75f)}) {
    const SplatPixelAlpha expected = SplatPixelAlphaCalculator::Run(splat, pixel_center, settings);
    const SplatPixelAlpha scalar = SplatPixelAlphaCalculator::AtOffset(
        splat.conic().x(), splat.conic().y(), splat.conic().z(), splat.opacity(),
        pixel_center.x() - splat.mean_pixel().x(), pixel_center.y() - splat.mean_pixel().y(),
        settings.min_alpha(), settings.max_alpha());
    EXPECT_EQ(scalar.offset, expected.offset);
    EXPECT_EQ(scalar.falloff, expected.falloff);
    EXPECT_EQ(scalar.alpha, expected.alpha);
    EXPECT_EQ(scalar.is_clamped, expected.is_clamped);
    EXPECT_EQ(scalar.is_contributing, expected.is_contributing);
  }
}

}  // namespace phase::core::geometry
