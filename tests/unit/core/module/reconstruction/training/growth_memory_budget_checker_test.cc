#include "core/module/reconstruction/training/growth_memory_budget_checker.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "core/cache/view_image_cache.h"
#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"
#include "core/module/reconstruction/training/initial_memory_budget_checker.h"
#include "core/module/reconstruction/training/optimization_memory_state.h"
#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "domain/splat/optimization_settings.h"
#include "scene_optimization_test_support.h"
#include "test_support/cpu_reference_rasterizer_test_support.h"

namespace phase::core::module {

using phase::test_support::SplatRasterizerWithCpuReference;

struct GrowthMemoryRun {
  static constexpr int kDensityCap_ = 100;
};

TEST(GrowthMemoryBudgetCheckerTest, GrowthBeyondTheBudgetWarnsOnceAndCapsTheCount) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(2);
  const int initial_count = static_cast<int>(scene.guess.size());
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(initial_count);
  const geometry::OptimizationMemoryEstimate estimate =
      geometry::OptimizationMemoryEstimateCalculator::Run(scene.guess, scene.views, settings);
  settings.set_memory_budget_bytes(
      estimate.RequiredBytesAt(static_cast<std::size_t>(initial_count), true));
  SplatRasterizerWithCpuReference rasterizer;
  const cache::ViewImageCache view_image_cache(0);
  SceneOptimizationResult result;
  OptimizationMemoryState state =
      InitialMemoryBudgetChecker(scene.views, rasterizer, view_image_cache)
          .Run(scene.guess, settings, &result);
  ASSERT_TRUE(result.warnings().empty());

  const GrowthMemoryBudgetChecker checker(scene.views, settings, rasterizer, view_image_cache);
  checker.Run(3, scene.guess, GrowthMemoryRun::kDensityCap_, &state);
  EXPECT_EQ(state.growth_suggested_count(), static_cast<std::size_t>(initial_count));
  checker.Run(4, scene.guess, GrowthMemoryRun::kDensityCap_, &state);
  ASSERT_EQ(state.growth_warnings().size(), 1u);
  EXPECT_NE(state.growth_warnings()[0].find("Before growing to 100 Gaussians at iteration 3"),
            std::string::npos)
      << state.growth_warnings()[0];
  EXPECT_NE(state.growth_warnings()[0].find("A Gaussian cap of at most"), std::string::npos);
  EXPECT_EQ(state.memory_cap_count(), static_cast<std::size_t>(initial_count));
}

TEST(GrowthMemoryBudgetCheckerTest, TheCapOnlyEverComesDown) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(2);
  const int initial_count = static_cast<int>(scene.guess.size());
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(initial_count);
  const geometry::OptimizationMemoryEstimate estimate =
      geometry::OptimizationMemoryEstimateCalculator::Run(scene.guess, scene.views, settings);
  settings.set_memory_budget_bytes(
      estimate.RequiredBytesAt(static_cast<std::size_t>(initial_count), true));
  SplatRasterizerWithCpuReference rasterizer;
  const cache::ViewImageCache view_image_cache(0);
  SceneOptimizationResult result;
  OptimizationMemoryState state =
      InitialMemoryBudgetChecker(scene.views, rasterizer, view_image_cache)
          .Run(scene.guess, settings, &result);
  state.set_memory_cap_count(static_cast<std::size_t>(initial_count) - 1);

  const GrowthMemoryBudgetChecker checker(scene.views, settings, rasterizer, view_image_cache);
  checker.Run(3, scene.guess, GrowthMemoryRun::kDensityCap_, &state);
  EXPECT_EQ(state.memory_cap_count(), static_cast<std::size_t>(initial_count) - 1);
}

}  // namespace phase::core::module
