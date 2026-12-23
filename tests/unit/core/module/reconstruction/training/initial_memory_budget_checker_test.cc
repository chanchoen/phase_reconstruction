#include "core/module/reconstruction/training/initial_memory_budget_checker.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "core/cache/view_image_cache.h"
#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"
#include "core/module/reconstruction/training/growth_memory_budget_checker.h"
#include "core/module/reconstruction/training/optimization_memory_state.h"
#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "domain/splat/optimization_settings.h"
#include "scene_optimization_test_support.h"
#include "test_support/cpu_reference_rasterizer_test_support.h"

namespace phase::core::module {

using phase::test_support::SplatRasterizerWithCpuReference;

struct InitialMemoryRun {
  static constexpr int kMaxGaussianCount_ = 2000;
  static constexpr std::size_t kCappedCount_ = 20;
};

static domain::splat::OptimizationSettings MakeSettings() {
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(InitialMemoryRun::kMaxGaussianCount_);
  return settings;
}

TEST(InitialMemoryBudgetCheckerTest, WithoutABudgetNothingIsWarned) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(2);
  const domain::splat::OptimizationSettings settings = MakeSettings();
  SplatRasterizerWithCpuReference rasterizer;
  const cache::ViewImageCache view_image_cache(0);
  SceneOptimizationResult result;
  OptimizationMemoryState state =
      InitialMemoryBudgetChecker(scene.views, rasterizer, view_image_cache)
          .Run(scene.guess, settings, &result);
  EXPECT_EQ(result.memory_budget_bytes(), 0u);
  EXPECT_TRUE(result.warnings().empty());
  EXPECT_EQ(result.memory_estimate().gaussian_count(),
            static_cast<std::size_t>(InitialMemoryRun::kMaxGaussianCount_));
  GrowthMemoryBudgetChecker(scene.views, settings, rasterizer, view_image_cache)
      .Run(3, scene.guess, InitialMemoryRun::kMaxGaussianCount_, &state);
  EXPECT_TRUE(state.growth_warnings().empty());
}

TEST(InitialMemoryBudgetCheckerTest, SuggestsAGaussianCapThatFits) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(2);
  domain::splat::OptimizationSettings settings = MakeSettings();
  const geometry::OptimizationMemoryEstimate estimate =
      geometry::OptimizationMemoryEstimateCalculator::Run(scene.guess, scene.views, settings);
  settings.set_memory_budget_bytes(estimate.RequiredBytesAt(InitialMemoryRun::kCappedCount_, true));
  SplatRasterizerWithCpuReference rasterizer;
  const cache::ViewImageCache view_image_cache(0);
  const InitialMemoryBudgetChecker checker(scene.views, rasterizer, view_image_cache);

  SceneOptimizationResult suggested;
  const OptimizationMemoryState state = checker.Run(scene.guess, settings, &suggested);
  ASSERT_EQ(suggested.warnings().size(), 1u);
  EXPECT_NE(suggested.warnings()[0].find("at most 20 fits"), std::string::npos);
  EXPECT_EQ(suggested.memory_warning_code(), InitialMemoryBudgetChecker::kGaussianCapSuggested_);
  EXPECT_EQ(suggested.suggested_max_gaussian_count(), InitialMemoryRun::kCappedCount_);
  EXPECT_EQ(state.memory_cap_count(), InitialMemoryRun::kCappedCount_);
}

TEST(InitialMemoryBudgetCheckerTest, ReportsWhenEvenTheInitialGaussiansDoNotFit) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(2);
  domain::splat::OptimizationSettings settings = MakeSettings();
  settings.set_memory_budget_bytes(1);
  SplatRasterizerWithCpuReference rasterizer;
  const cache::ViewImageCache view_image_cache(0);
  SceneOptimizationResult result;
  InitialMemoryBudgetChecker(scene.views, rasterizer, view_image_cache)
      .Run(scene.guess, settings, &result);
  EXPECT_EQ(result.memory_warning_code(), InitialMemoryBudgetChecker::kInitialDoesNotFit_);
  EXPECT_GT(result.memory_required_bytes(), 1u);
  EXPECT_TRUE(result.memory_budget_covers_host());
}

}  // namespace phase::core::module
