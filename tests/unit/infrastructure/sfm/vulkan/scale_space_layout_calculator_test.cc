#include "infrastructure/sfm/vulkan/scale_space_layout_calculator.h"

#include <gtest/gtest.h>

#include <cmath>

namespace phase::infrastructure::sfm {

TEST(ScaleSpaceLayoutCalculatorTest, StartsWithTheDoubledImageAndHalvesEachOctave) {
  const ScaleSpaceLayout layout = ScaleSpaceLayoutCalculator::Run(960, 720);
  ASSERT_EQ(layout.octaves().size(), 4u);
  EXPECT_EQ(layout.octaves()[0].octave(), -1);
  EXPECT_EQ(layout.octaves()[0].width(), 1920u);
  EXPECT_EQ(layout.octaves()[0].height(), 1440u);
  EXPECT_EQ(layout.octaves()[0].PixelStep(), 0.5f);
  EXPECT_EQ(layout.octaves()[3].octave(), 2);
  EXPECT_EQ(layout.octaves()[3].width(), 240u);
  EXPECT_EQ(layout.octaves()[3].height(), 180u);
  EXPECT_EQ(layout.octaves()[3].PixelStep(), 4.0f);
  EXPECT_EQ(layout.octaves()[1].PixelCount(), 960u * 720u);
}

TEST(ScaleSpaceLayoutCalculatorTest, DropsOctavesThatWouldBeTooSmall) {
  const ScaleSpaceLayout layout = ScaleSpaceLayoutCalculator::Run(16, 16);
  ASSERT_EQ(layout.octaves().size(), 3u);
  EXPECT_EQ(layout.octaves().back().width(), 8u);
}

TEST(ScaleSpaceLayoutCalculatorTest, ReturnsNoOctavesForATinyImage) {
  const ScaleSpaceLayout layout = ScaleSpaceLayoutCalculator::Run(15, 200);
  EXPECT_TRUE(layout.octaves().empty());
  EXPECT_TRUE(layout.blur_weights().empty());
}

TEST(ScaleSpaceLayoutCalculatorTest, BlurRowsAreNormalizedAndFitTheirRadius) {
  const ScaleSpaceLayout layout = ScaleSpaceLayoutCalculator::Run(64, 64);
  ASSERT_EQ(layout.blur_radii().size(), ScaleSpaceLayoutCalculator::kLevelCount_);
  ASSERT_EQ(layout.blur_weights().size(), ScaleSpaceLayoutCalculator::kLevelCount_ *
                                              ScaleSpaceLayoutCalculator::kBlurWeightRowSize_);
  for (std::uint32_t row = 0; row < ScaleSpaceLayoutCalculator::kLevelCount_; ++row) {
    const float* weights =
        layout.blur_weights().data() + row * ScaleSpaceLayoutCalculator::kBlurWeightRowSize_;
    double sum = weights[0];
    for (std::uint32_t tap = 1; tap < ScaleSpaceLayoutCalculator::kBlurWeightRowSize_; ++tap) {
      sum += 2.0 * weights[tap];
      if (tap > layout.blur_radii()[row]) {
        EXPECT_EQ(weights[tap], 0.0f);
      }
    }
    EXPECT_NEAR(sum, 1.0, 1e-5);
    EXPECT_LT(layout.blur_radii()[row], ScaleSpaceLayoutCalculator::kBlurWeightRowSize_);
  }
  EXPECT_EQ(layout.blur_radii()[0], 5u);
  EXPECT_EQ(layout.blur_radii()[5], 13u);
}

TEST(ScaleSpaceLayoutCalculatorTest, SigmaDoublesEveryOctaveResolutionScales) {
  EXPECT_NEAR(ScaleSpaceLayoutCalculator::CalculateSigma(-1.0f), 1.6f, 1e-5f);
  EXPECT_NEAR(ScaleSpaceLayoutCalculator::CalculateSigma(2.0f), 3.2f, 1e-5f);
  EXPECT_NEAR(ScaleSpaceLayoutCalculator::CalculateSigma(0.0f), 1.6f * std::cbrt(2.0f), 1e-5f);
}

}  // namespace phase::infrastructure::sfm
