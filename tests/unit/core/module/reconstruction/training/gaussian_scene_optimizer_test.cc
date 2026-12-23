#include "core/module/reconstruction/training/gaussian_scene_optimizer.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <stop_token>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/module/reconstruction/training/scene_optimization_test_support.h"
#include "domain/frame/optimization_view.h"
#include "domain/splat/optimization_settings.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/host_training_rasterizer.h"
#include "test_support/vulkan_rasterizer_test_support.h"

namespace phase::core::module {
static domain::splat::OptimizationSettings MakeSceneSettings(int max_iterations) {
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(max_iterations);
  settings.set_max_gaussian_count(8);
  settings.set_random_seed(7);
  return settings;
}

TEST(GaussianSceneOptimizer, TrainsOneLevelForTheGivenIterationsOnVulkan) {
  const std::shared_ptr<core::ports::SplatRasterizerBackend> vulkan =
      phase::test_support::MakeVulkanRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << phase::test_support::VulkanRasterizerUnavailableReason();
  }
  test_support::SceneOptimizationTestScene scene = test_support::MakeSceneOptimizationTestScene(4);
  for (std::size_t index = 0; index < scene.views.size(); ++index) {
    domain::frame::OptimizationView& view = scene.views[index];
    view.camera().translation_camera_from_world().x() = 0.5f * static_cast<float>(index);
    view.image() =
        phase::test_support::MakeCodeImage(*geometry::SplatForwardRasterizerWithSorting::Run(
            scene.truth, view.camera(), test_support::MakeTargetRenderSettings(view.camera())));
  }
  const domain::splat::OptimizationSettings settings = MakeSceneSettings(3000);
  const SceneOptimizationResult result = *GaussianSceneOptimizer::Run(
      scene.guess, scene.views, settings, vulkan, std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(result.stop(), SceneOptimizationStop::kCompleted);
  ASSERT_TRUE(result.gaussians().IsValid());
  ASSERT_EQ(result.iteration_reports().size(), 3000u);
  for (std::size_t index = 0; index < result.iteration_reports().size(); ++index) {
    EXPECT_EQ(result.iteration_reports()[index].iteration(), static_cast<int>(index));
  }
  ASSERT_EQ(result.cameras().size(), scene.views.size());
  for (std::size_t index = 0; index < scene.views.size(); ++index) {
    EXPECT_EQ(result.cameras()[index], scene.views[index].camera());
  }
}

TEST(GaussianSceneOptimizer, TrainsNoMoreShBandsThanTheSettingsAllow) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(4);
  domain::splat::GaussianSet guess = scene.guess;
  const Eigen::Index base_columns = guess.sh_coefficients().cols();
  guess.sh_coefficients().conservativeResize(Eigen::NoChange,
                                             domain::splat::GaussianSet::ShColumnCount(1));
  guess.sh_coefficients()
      .rightCols(guess.sh_coefficients().cols() - base_columns)
      .setConstant(0.1f);
  guess.set_sh_degree(1);
  ASSERT_TRUE(guess.IsValid());
  domain::splat::OptimizationSettings settings = MakeSceneSettings(20);
  settings.set_max_sh_degree(0);
  const SceneOptimizationResult result = *GaussianSceneOptimizer::Run(
      guess, scene.views, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(result.stop(), SceneOptimizationStop::kCompleted);
  EXPECT_EQ(result.gaussians().sh_degree(), 0);
  EXPECT_EQ(result.gaussians().sh_coefficients().cols(),
            domain::splat::GaussianSet::ShColumnCount(0));
}

TEST(GaussianSceneOptimizer, ReportsEveryIterationToTheSceneReporter) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(4);
  const domain::splat::OptimizationSettings settings = MakeSceneSettings(60);
  const std::shared_ptr<test_support::SceneOptimizationProgressRecorder> recorder =
      std::make_shared<test_support::SceneOptimizationProgressRecorder>();
  const SceneOptimizationResult result = *GaussianSceneOptimizer::Run(
      scene.guess, scene.views, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>(), {}, recorder);
  ASSERT_EQ(result.stop(), SceneOptimizationStop::kCompleted);
  ASSERT_EQ(recorder->reports.size(), 60u);
  for (std::size_t index = 0; index < recorder->reports.size(); ++index) {
    EXPECT_EQ(recorder->reports[index].iteration(), static_cast<int>(index));
    EXPECT_EQ(recorder->totals[index], 60);
  }
  ASSERT_FALSE(recorder->fractions.empty());
  EXPECT_FLOAT_EQ(recorder->fractions.back(), 1.0f);
}

TEST(GaussianSceneOptimizer, CancelledRunReturnsTheInitialSet) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(3);
  std::stop_source stop_source;
  stop_source.request_stop();
  const SceneOptimizationResult result = *GaussianSceneOptimizer::Run(
      scene.guess, scene.views, MakeSceneSettings(60),
      phase::test_support::MakeHostTrainingRasterizer(), std::make_shared<cache::ViewImageCache>(),
      stop_source.get_token());
  EXPECT_TRUE(result.was_cancelled());
  EXPECT_EQ(result.stop(), SceneOptimizationStop::kCancelled);
  EXPECT_EQ(result.gaussians().size(), scene.guess.size());
  EXPECT_TRUE(result.iteration_reports().empty());
}

TEST(GaussianSceneOptimizer, RejectsSettingsOutOfRangeAndMissingViews) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(2);
  domain::splat::OptimizationSettings settings = MakeSceneSettings(60);
  settings.set_pose_learning_rate(-1.0f);
  const SceneOptimizationResult result = *GaussianSceneOptimizer::Run(
      scene.guess, scene.views, settings, phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  EXPECT_EQ(result.stop(), SceneOptimizationStop::kAborted);
  ASSERT_TRUE(result.failure().has_value());
  EXPECT_EQ(*result.failure(), domain::splat::SceneOptimizationFailure::kSettingsOutOfRange);
  const SceneOptimizationResult without_views = *GaussianSceneOptimizer::Run(
      scene.guess, {}, MakeSceneSettings(60), phase::test_support::MakeHostTrainingRasterizer(),
      std::make_shared<cache::ViewImageCache>());
  ASSERT_TRUE(without_views.failure().has_value());
  EXPECT_EQ(*without_views.failure(), domain::splat::SceneOptimizationFailure::kNoViews);
}

}  // namespace phase::core::module
