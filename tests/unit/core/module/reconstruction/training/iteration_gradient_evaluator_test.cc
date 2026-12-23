#include "core/module/reconstruction/training/iteration_gradient_evaluator.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/metric/image_metric_calculator.h"
#include "core/geometry/subset_selection/view_visit_scheduler.h"
#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"
#include "core/module/reconstruction/training/scene_optimization_test_support.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/photometric_loss.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image.h"
#include "domain/splat/optimization_settings.h"
#include "domain/splat/render_settings.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/host_training_rasterizer.h"

namespace phase::core::module {

using phase::test_support::HostTrainingRasterizer;

static IterationGradientEvaluator MakeCalculator(
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings, SceneOptimizationStageFailure* failure,
    std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer =
        std::make_shared<HostTrainingRasterizer>()) {
  return IterationGradientEvaluator(views, settings, std::move(rasterizer),
                                    std::make_shared<cache::ViewImageCache>(1), failure);
}

class LossWeightRecordingRasterizer final : public HostTrainingRasterizer {
 public:
  std::optional<ports::SplatRasterizerLossAndBackwardResult> LossAndBackward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const ports::SplatRasterizerCache> cache,
      const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight) override {
    loss_weight_sizes.push_back(static_cast<int>(loss_weight.size()));
    return HostTrainingRasterizer::LossAndBackward(gaussians, camera, settings, std::move(cache),
                                                   codes, loss_weight);
  }

  std::vector<int> loss_weight_sizes;
};

static geometry::ViewVisit MakeVisit(int view_index, int next_view_index) {
  geometry::ViewVisit visit;
  visit.set_view_index(view_index);
  visit.set_next_view_index(next_view_index);
  return visit;
}

TEST(IterationGradientEvaluatorTest, LossAndPsnrMatchTheReferenceRender) {
  const test_support::SceneOptimizationTestScene scene =
      test_support::MakeSceneOptimizationTestScene(2);
  domain::splat::OptimizationSettings settings;
  SceneOptimizationStageFailure failure;
  IterationGradientEvaluator calculator = MakeCalculator(scene.views, settings, &failure);
  const domain::frame::PinholeCamera& camera = scene.views[1].camera();
  const std::optional<IterationGradients> result =
      calculator.Run(0, MakeVisit(1, 0), scene.guess, camera);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(result->view_index(), 1);
  EXPECT_EQ(result->gradients().positions().rows(), scene.guess.size());

  domain::splat::RenderSettings render_settings = test_support::MakeTargetRenderSettings(camera);

  const std::shared_ptr<domain::frame::RenderedImage> rendered =
      geometry::SplatForwardRasterizerWithSorting::Run(scene.guess, camera, render_settings);
  const domain::frame::PhotometricLoss loss = *HostTrainingRasterizer::LossOfCodes(
      *rendered, *scene.views[1].image().codes(), domain::frame::LossWeightPlane());
  EXPECT_EQ(result->loss().value(), loss.value());
  EXPECT_EQ(result->peak_signal_to_noise_ratio(),
            geometry::ImageMetricCalculator::PeakSignalToNoiseRatio(loss.mean_squared_error()));
}

TEST(IterationGradientEvaluatorTest, EveryViewTakesTheDeviceLossWithItsLossWeight) {
  test_support::SceneOptimizationTestScene scene = test_support::MakeSceneOptimizationTestScene(2);
  scene.views[1].loss_weight() = domain::frame::LossWeightPlane::Constant(
      scene.views[1].camera().height(), scene.views[1].camera().width(), 128);
  const domain::splat::OptimizationSettings settings;
  SceneOptimizationStageFailure failure;
  const std::shared_ptr<LossWeightRecordingRasterizer> rasterizer =
      std::make_shared<LossWeightRecordingRasterizer>();
  IterationGradientEvaluator calculator =
      MakeCalculator(scene.views, settings, &failure, rasterizer);
  const std::optional<IterationGradients> plain =
      calculator.Run(0, MakeVisit(0, 1), scene.guess, scene.views[0].camera());
  const std::optional<IterationGradients> masked =
      calculator.Run(1, MakeVisit(1, 0), scene.guess, scene.views[1].camera());
  ASSERT_TRUE(plain.has_value());
  ASSERT_TRUE(masked.has_value());
  EXPECT_EQ(rasterizer->loss_weight_sizes,
            (std::vector<int>{0, static_cast<int>(scene.views[1].loss_weight().size())}));
  EXPECT_FALSE(failure.failure().has_value());
}

TEST(IterationGradientEvaluatorTest, EarlyIterationsWorkOnTheDownscaledTarget) {
  test_support::SceneOptimizationTestScene scene = test_support::MakeSceneOptimizationTestScene(1);
  scene.views[0].set_camera(geometry::test_support::MakeCamera(64, 48, 80.0f));
  scene.views[0].image() =
      phase::test_support::MakeCodeImage(*geometry::SplatForwardRasterizerWithSorting::Run(
          scene.truth, scene.views[0].camera(),
          test_support::MakeTargetRenderSettings(scene.views[0].camera())));
  domain::splat::OptimizationSettings settings;
  settings.set_max_iterations(200);
  SceneOptimizationStageFailure failure;
  IterationGradientEvaluator calculator = MakeCalculator(scene.views, settings, &failure);
  const std::optional<IterationGradients> coarse =
      calculator.Run(0, MakeVisit(0, 0), scene.guess, scene.views[0].camera());
  ASSERT_TRUE(coarse.has_value());
  EXPECT_EQ(coarse->loss().gradient().red().rows(), scene.views[0].camera().height() / 2);
  EXPECT_EQ(coarse->loss().gradient().red().cols(), scene.views[0].camera().width() / 2);
  const std::optional<IterationGradients> full =
      calculator.Run(100, MakeVisit(0, 0), scene.guess, scene.views[0].camera());
  ASSERT_TRUE(full.has_value());
  EXPECT_EQ(full->loss().gradient().red().cols(), scene.views[0].camera().width());
}

TEST(IterationGradientEvaluatorTest, AViewWithoutAReadableTargetRecordsTheFailureAndView) {
  test_support::SceneOptimizationTestScene scene = test_support::MakeSceneOptimizationTestScene(2);
  scene.views[1].set_image(domain::frame::ViewImage());
  scene.views[1].image().set_width(scene.views[1].camera().width());
  scene.views[1].image().set_height(scene.views[1].camera().height());
  domain::splat::OptimizationSettings settings;
  SceneOptimizationStageFailure failure;
  IterationGradientEvaluator calculator = MakeCalculator(scene.views, settings, &failure);
  EXPECT_FALSE(failure.failure().has_value());
  EXPECT_FALSE(
      calculator.Run(0, MakeVisit(1, 0), scene.guess, scene.views[1].camera()).has_value());
  ASSERT_TRUE(failure.failure().has_value());
  EXPECT_EQ(*failure.failure(), domain::splat::SceneOptimizationFailure::kViewWithoutTarget);
  EXPECT_EQ(failure.view_index(), 1u);
}

}  // namespace phase::core::module
