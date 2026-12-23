#include "core/geometry/optimization/structure_densification_schedule_calculator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

static domain::splat::OptimizationSettings ReferenceRun(int max_iterations) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(max_iterations);
  return settings;
}

static std::vector<int> Steps(const domain::splat::OptimizationSettings& settings,
                              bool (StructureDensificationEvents::*selected)() const) {
  std::vector<int> steps;
  const int max_iterations = settings.max_iterations();
  for (int iteration = 0; iteration < max_iterations; ++iteration) {
    if ((StructureDensificationScheduleCalculator::Run(settings, iteration).*selected)()) {
      steps.push_back(iteration + 1);
    }
  }
  return steps;
}

TEST(StructureDensificationScheduleCalculatorTest, ReferenceRunTicksEveryHundredStepsUpTo1900) {
  const std::vector<int> ticks =
      Steps(ReferenceRun(3000), &StructureDensificationEvents::densifies);
  ASSERT_FALSE(ticks.empty());
  EXPECT_EQ(ticks.front(), 200);
  EXPECT_EQ(ticks.back(), 1900);
  EXPECT_EQ(ticks.size(), 17u);
}

TEST(StructureDensificationScheduleCalculatorTest, StructureTicksAndTheResetFollowTheReference) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(3000);
  EXPECT_EQ(Steps(settings, &StructureDensificationEvents::is_structure_tick),
            (std::vector<int>{500, 1000, 1500}));
  EXPECT_EQ(Steps(settings, &StructureDensificationEvents::resets_opacity),
            (std::vector<int>{1200}));
}

TEST(StructureDensificationScheduleCalculatorTest, LongerRunsKeepTheSameStructureTicks) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(7000);
  const std::vector<int> structure =
      Steps(settings, &StructureDensificationEvents::is_structure_tick);
  EXPECT_EQ(structure.size(), 3u);
  for (const int step : structure) {
    EXPECT_TRUE(StructureDensificationScheduleCalculator::Run(settings, step - 1).densifies());
  }
}

TEST(StructureDensificationScheduleCalculatorTest, StatisticsStopAfterTheLastTick) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(3000);
  EXPECT_TRUE(StructureDensificationScheduleCalculator::Run(settings, 0).collects_gradients());
  EXPECT_TRUE(StructureDensificationScheduleCalculator::Run(settings, 9).scores_structure());
  EXPECT_FALSE(StructureDensificationScheduleCalculator::Run(settings, 10).scores_structure());
  const StructureDensificationEvents after =
      StructureDensificationScheduleCalculator::Run(settings, 1900);
  EXPECT_FALSE(after.collects_gradients());
  EXPECT_FALSE(after.scores_structure());
  EXPECT_FALSE(after.densifies());
}

TEST(StructureDensificationScheduleCalculatorTest, RemovalCostWindowFollowsTheLastTick) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(3000);
  const std::vector<int> window =
      Steps(settings, &StructureDensificationEvents::collects_removal_cost);
  ASSERT_EQ(window.size(), 200u);
  EXPECT_EQ(window.front(), 1901);
  EXPECT_EQ(window.back(), 2100);
  EXPECT_EQ(Steps(settings, &StructureDensificationEvents::prunes_by_removal_cost),
            (std::vector<int>{2100}));
  for (const int step : window) {
    const StructureDensificationEvents events =
        StructureDensificationScheduleCalculator::Run(settings, step - 1);
    EXPECT_FALSE(events.densifies());
    EXPECT_FALSE(events.resets_opacity());
    EXPECT_FALSE(events.collects_gradients());
  }
}

TEST(StructureDensificationScheduleCalculatorTest, RemovalCostWindowScalesWithTheRunLength) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(5000);
  const std::vector<int> window =
      Steps(settings, &StructureDensificationEvents::collects_removal_cost);
  ASSERT_FALSE(window.empty());
  const std::vector<int> ticks = Steps(settings, &StructureDensificationEvents::densifies);
  ASSERT_FALSE(ticks.empty());
  EXPECT_GT(window.front(), ticks.back());
  EXPECT_EQ(window.front(), 3168);
  EXPECT_EQ(window.back(), 3500);
  EXPECT_EQ(Steps(settings, &StructureDensificationEvents::prunes_by_removal_cost),
            (std::vector<int>{3500}));
}

TEST(StructureDensificationScheduleCalculatorTest,
     SmoothingFollowsEveryTickAndThenEveryHundredSteps) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(3000);
  const std::vector<int> updates =
      Steps(settings, &StructureDensificationEvents::updates_smoothing_filter);
  const std::vector<int> ticks = Steps(settings, &StructureDensificationEvents::densifies);
  ASSERT_GE(updates.size(), ticks.size());
  EXPECT_TRUE(std::equal(ticks.begin(), ticks.end(), updates.begin()));
  std::vector<int> after_growth;
  for (int step = 2000; step <= 3000; step += 100) {
    after_growth.push_back(step);
  }
  EXPECT_EQ(
      std::vector<int>(updates.begin() + static_cast<std::ptrdiff_t>(ticks.size()), updates.end()),
      after_growth)
      << "the removal-cost prune at 2100 is among them";
}

TEST(StructureDensificationScheduleCalculatorTest, SmoothingUpdatesScaleWithTheRunLength) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(6000);
  const std::vector<int> updates =
      Steps(settings, &StructureDensificationEvents::updates_smoothing_filter);
  ASSERT_FALSE(updates.empty());
  EXPECT_EQ(updates.back(), 6000);
  EXPECT_EQ(updates[updates.size() - 2], 5800);
}

TEST(StructureDensificationScheduleCalculatorTest, BigSplatsArePrunedAfterTheFirstReset) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(3000);
  EXPECT_FALSE(StructureDensificationScheduleCalculator::Run(settings, 1199).prunes_big_splats());
  EXPECT_TRUE(StructureDensificationScheduleCalculator::Run(settings, 1200).prunes_big_splats());
}

TEST(StructureDensificationScheduleCalculatorTest, ScaleStepsFollowsTheRunLength) {
  const domain::splat::OptimizationSettings settings = ReferenceRun(6000);
  EXPECT_EQ(StructureDensificationScheduleCalculator::ScaleSteps(settings, 100, 1), 200);
  EXPECT_EQ(StructureDensificationScheduleCalculator::ScaleSteps(settings, 0, 1), 1);
}

}  // namespace phase::core::geometry
