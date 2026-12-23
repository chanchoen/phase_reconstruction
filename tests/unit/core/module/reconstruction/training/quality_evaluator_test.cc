#include "core/module/reconstruction/training/quality_evaluator.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference_rasterizer_test_support.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::module {

static std::vector<domain::frame::OptimizationView> MakeViews(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    int count) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(camera.width());
  settings.set_image_height(camera.height());
  settings.set_background_rgb(Eigen::Vector3f::Zero());
  const domain::frame::ViewImage image = phase::test_support::MakeCodeImage(
      *geometry::SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings));
  std::vector<domain::frame::OptimizationView> views(static_cast<std::size_t>(count));
  for (auto& view : views) {
    view.set_camera(camera);
    view.set_image(image);
  }
  return views;
}

TEST(QualityEvaluatorTest, EvaluatesEveryNthViewAndNamesThem) {
  const domain::frame::PinholeCamera camera = geometry::test_support::MakeCamera(40, 30, 35.0f);
  const domain::splat::GaussianSet gaussians =
      geometry::test_support::GenerateRandomScene(camera, 20, 1, 7);
  const std::vector<domain::frame::OptimizationView> views = MakeViews(gaussians, camera, 5);
  cache::ViewImageCache view_image_cache;
  const QualityEvaluation quality =
      QualityEvaluator::Run(gaussians, views, {"a.png", "b.png", "c.png"}, 2,
                            phase::test_support::MakeCpuReferenceRasterizer(), view_image_cache);
  EXPECT_EQ(quality.failure(), QualityEvaluationFailure::kNone);
  EXPECT_EQ(quality.view_indices(), (std::vector<std::size_t>{0, 2, 4}));
  EXPECT_EQ(quality.view_names(), (std::vector<std::string>{"a.png", "c.png", "view_4"}));
  EXPECT_EQ(quality.rasterizer_backend(), "cpu");
  ASSERT_NE(quality.evaluation(), nullptr);
  ASSERT_EQ(quality.evaluation()->views().size(), 3u);
  EXPECT_NEAR(quality.evaluation()->mean_structural_similarity(), 1.0, 1e-3);
}

TEST(QualityEvaluatorTest, RejectsNoViewsBeforeEmptyGaussians) {
  const domain::splat::GaussianSet empty = geometry::test_support::MakeEmptySet(0);
  cache::ViewImageCache view_image_cache;
  EXPECT_EQ(
      QualityEvaluator::Run(empty, {}, {}, 1, phase::test_support::MakeCpuReferenceRasterizer(),
                            view_image_cache)
          .failure(),
      QualityEvaluationFailure::kNoViews);
  std::vector<domain::frame::OptimizationView> views(1);
  EXPECT_EQ(
      QualityEvaluator::Run(empty, views, {}, 1, phase::test_support::MakeCpuReferenceRasterizer(),
                            view_image_cache)
          .failure(),
      QualityEvaluationFailure::kEmptyGaussians);
}

TEST(QualityEvaluatorTest, AViewWithoutTargetFailsTheEvaluation) {
  const domain::frame::PinholeCamera camera = geometry::test_support::MakeCamera(40, 30, 35.0f);
  const domain::splat::GaussianSet gaussians =
      geometry::test_support::GenerateRandomScene(camera, 5, 1, 3);
  std::vector<domain::frame::OptimizationView> views(1);
  views[0].set_camera(camera);
  cache::ViewImageCache view_image_cache;
  const QualityEvaluation quality = QualityEvaluator::Run(
      gaussians, views, {}, 1, phase::test_support::MakeCpuReferenceRasterizer(), view_image_cache);
  EXPECT_EQ(quality.failure(), QualityEvaluationFailure::kEvaluationFailed);
  ASSERT_NE(quality.evaluation(), nullptr);
  EXPECT_TRUE(quality.evaluation()->failure().has_value());
}

}  // namespace phase::core::module
