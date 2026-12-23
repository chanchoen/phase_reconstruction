#include "core/geometry/optimization/optimization_quality_settings_calculator.h"

#include <gtest/gtest.h>

#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

TEST(OptimizationQualitySettingsCalculatorTest, PresetsSetFixedRunLengthsAndCaps) {
  const domain::splat::OptimizationSettings defaults;
  const domain::splat::OptimizationSettings draft = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kDraft, defaults);
  const domain::splat::OptimizationSettings standard = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kStandard, defaults);
  const domain::splat::OptimizationSettings high = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kHigh, defaults);
  EXPECT_EQ(draft.max_iterations(), 3000);
  EXPECT_EQ(draft.max_gaussian_count(), 500000);
  EXPECT_EQ(standard.max_iterations(), 5000);
  EXPECT_EQ(standard.max_gaussian_count(), 1000000);
  EXPECT_EQ(high.max_iterations(), 10000);
  EXPECT_EQ(high.max_gaussian_count(), 2000000);
  EXPECT_EQ(draft.max_sh_degree(), 2);
  EXPECT_EQ(standard.max_sh_degree(), 3);
  EXPECT_EQ(high.max_sh_degree(), 3);
}

TEST(OptimizationQualitySettingsCalculatorTest, KeepsEverySettingThePresetDoesNotOwn) {
  domain::splat::OptimizationSettings settings;
  settings.set_random_seed(9);
  settings.set_enable_pose_refinement(true);
  const domain::splat::OptimizationSettings draft = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kDraft, settings);
  EXPECT_EQ(draft.random_seed(), 9u);
  EXPECT_TRUE(draft.enable_pose_refinement());
  EXPECT_EQ(draft.max_iterations(), 3000);
}

}  // namespace phase::core::geometry
