#include "core/geometry/optimization/optimization_quality_settings_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>

#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

TEST(OptimizationQualitySettingsCalculatorTest, PresetsSetRunLengthsAndCaps) {
  const domain::splat::OptimizationSettings defaults;
  const domain::splat::OptimizationSettings draft = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kDraft, 0, defaults);
  const domain::splat::OptimizationSettings standard = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kStandard, 0, defaults);
  const domain::splat::OptimizationSettings high = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kHigh, 0, defaults);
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
      domain::splat::OptimizationQuality::kDraft, 0, settings);
  EXPECT_EQ(draft.random_seed(), 9u);
  EXPECT_TRUE(draft.enable_pose_refinement());
  EXPECT_EQ(draft.max_iterations(), 3000);
}

TEST(OptimizationQualitySettingsCalculatorTest, KeepsThePresetRunLengthUpToTheReferenceViewCount) {
  const domain::splat::OptimizationSettings defaults;
  for (const std::size_t view_count : {std::size_t{1}, std::size_t{161}, std::size_t{250}}) {
    EXPECT_EQ(OptimizationQualitySettingsCalculator::Run(
                  domain::splat::OptimizationQuality::kStandard, view_count, defaults)
                  .max_iterations(),
              5000);
  }
}

TEST(OptimizationQualitySettingsCalculatorTest, RunsLongerInProportionToMoreViews) {
  const domain::splat::OptimizationSettings defaults;
  EXPECT_EQ(OptimizationQualitySettingsCalculator::Run(domain::splat::OptimizationQuality::kDraft,
                                                       1000, defaults)
                .max_iterations(),
            12000);
  EXPECT_EQ(OptimizationQualitySettingsCalculator::Run(
                domain::splat::OptimizationQuality::kStandard, 1000, defaults)
                .max_iterations(),
            20000);
  EXPECT_EQ(OptimizationQualitySettingsCalculator::Run(domain::splat::OptimizationQuality::kHigh,
                                                       1000, defaults)
                .max_iterations(),
            40000);
  EXPECT_EQ(OptimizationQualitySettingsCalculator::Run(
                domain::splat::OptimizationQuality::kStandard, 251, defaults)
                .max_iterations(),
            5020);
  EXPECT_EQ(OptimizationQualitySettingsCalculator::Run(
                domain::splat::OptimizationQuality::kStandard, 1000, defaults)
                .max_gaussian_count(),
            1000000);
}

}  // namespace phase::core::geometry
