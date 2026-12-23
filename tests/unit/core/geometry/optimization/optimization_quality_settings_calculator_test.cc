#include "core/geometry/optimization/optimization_quality_settings_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>

#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

static int IterationsFor(domain::splat::OptimizationQuality quality, std::size_t view_count) {
  return OptimizationQualitySettingsCalculator::Run(
             quality, view_count, OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_,
             domain::splat::OptimizationSettings())
      .max_iterations();
}

static int StandardIterationsFor(std::size_t view_count, std::size_t iterations_per_view) {
  return OptimizationQualitySettingsCalculator::Run(domain::splat::OptimizationQuality::kStandard,
                                                    view_count, iterations_per_view,
                                                    domain::splat::OptimizationSettings())
      .max_iterations();
}

TEST(OptimizationQualitySettingsCalculatorTest, PresetsSetRunLengthsAndCaps) {
  const domain::splat::OptimizationSettings defaults;
  const domain::splat::OptimizationSettings draft = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kDraft, 1,
      OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_, defaults);
  const domain::splat::OptimizationSettings standard = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kStandard, 1,
      OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_, defaults);
  const domain::splat::OptimizationSettings high = OptimizationQualitySettingsCalculator::Run(
      domain::splat::OptimizationQuality::kHigh, 1,
      OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_, defaults);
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
      domain::splat::OptimizationQuality::kDraft, 1,
      OptimizationQualitySettingsCalculator::kDefaultIterationsPerView_, settings);
  EXPECT_EQ(draft.random_seed(), 9u);
  EXPECT_TRUE(draft.enable_pose_refinement());
  EXPECT_EQ(draft.max_iterations(), 3000);
}

TEST(OptimizationQualitySettingsCalculatorTest, AFewViewsKeepTheShortestRunOfThePreset) {
  for (const std::size_t view_count : {std::size_t{1}, std::size_t{161}, std::size_t{300}}) {
    EXPECT_EQ(IterationsFor(domain::splat::OptimizationQuality::kDraft, view_count), 3000);
    EXPECT_EQ(IterationsFor(domain::splat::OptimizationQuality::kStandard, view_count), 5000);
    EXPECT_EQ(IterationsFor(domain::splat::OptimizationQuality::kHigh, view_count), 10000);
  }
}

TEST(OptimizationQualitySettingsCalculatorTest, ManyViewsRunTenIterationsPerViewInEveryPreset) {
  EXPECT_EQ(IterationsFor(domain::splat::OptimizationQuality::kDraft, 3000), 30000);
  EXPECT_EQ(IterationsFor(domain::splat::OptimizationQuality::kStandard, 3000), 30000);
  EXPECT_EQ(IterationsFor(domain::splat::OptimizationQuality::kHigh, 3000), 30000);
}

TEST(OptimizationQualitySettingsCalculatorTest, TheCallerSetsTheIterationsPerView) {
  EXPECT_EQ(StandardIterationsFor(1000, 20), 20000);
  EXPECT_EQ(StandardIterationsFor(1000, 5), 5000);
  EXPECT_EQ(StandardIterationsFor(1000, 3), 5000);
  EXPECT_EQ(StandardIterationsFor(1000, 0), 5000);
}

TEST(OptimizationQualitySettingsCalculatorTest, TheRunLengthStaysWithinAnInteger) {
  EXPECT_EQ(StandardIterationsFor(std::size_t{1} << 40, std::numeric_limits<std::size_t>::max()),
            std::numeric_limits<int>::max());
  EXPECT_EQ(IterationsFor(domain::splat::OptimizationQuality::kStandard, std::size_t{1} << 40),
            std::numeric_limits<int>::max());
}

}  // namespace phase::core::geometry
