#include "core/module/reconstruction/training/render_quality_evaluator.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference_rasterizer_test_support.h"
#include "test_support/host_training_rasterizer.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::module {

using phase::test_support::SplatRasterizerWithCpuReference;

static domain::frame::ViewImage RenderCodes(const domain::splat::GaussianSet& gaussians,
                                            const domain::frame::PinholeCamera& camera,
                                            const domain::splat::RenderSettings& settings) {
  return phase::test_support::MakeCodeImage(
      *geometry::SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings));
}

TEST(RenderQualityEvaluator, ATargetRenderedFromTheSetScoresPerfectSsim) {
  const domain::frame::PinholeCamera camera = geometry::test_support::MakeCamera(40, 30, 35.0f);
  const domain::splat::GaussianSet gaussians =
      geometry::test_support::GenerateRandomScene(camera, 20, 1, 7);
  domain::splat::RenderSettings settings = geometry::test_support::MakeSettings(camera);
  settings.set_background_rgb(Eigen::Vector3f::Zero());
  std::vector<domain::frame::OptimizationView> views(1);
  views[0].set_camera(camera);
  views[0].image() = RenderCodes(gaussians, camera, settings);
  SplatRasterizerWithCpuReference rasterizer;
  cache::ViewImageCache view_image_cache;
  const RenderQualityEvaluation evaluation =
      *RenderQualityEvaluator::Run(gaussians, views, rasterizer, view_image_cache);
  ASSERT_EQ(evaluation.views().size(), 1u);
  EXPECT_NEAR(evaluation.mean_structural_similarity(), 1.0, 1e-3);
  EXPECT_GT(evaluation.mean_peak_signal_to_noise_ratio(), 50.0);
  const RenderQualityEvaluation psnr_only =
      *RenderQualityEvaluator::Run(gaussians, views, rasterizer, view_image_cache, false);
  EXPECT_FALSE(psnr_only.failure().has_value());
  EXPECT_EQ(psnr_only.mean_peak_signal_to_noise_ratio(),
            evaluation.mean_peak_signal_to_noise_ratio());
  EXPECT_EQ(psnr_only.mean_structural_similarity(), 0.0);
  EXPECT_TRUE(RenderQualityEvaluator::Run(gaussians, {}, rasterizer, view_image_cache)
                  ->failure()
                  .has_value());
}

class FixedDissimilarityLoss final : public ports::PhotometricLossCalculator {
 public:
  static constexpr double kDissimilarity_ = 0.125;

  std::string backend_name() const override { return "fixed"; }
  domain::frame::PhotometricLoss Run(const domain::frame::RenderedImage&,
                                     const domain::frame::RenderedImage&) override {
    domain::frame::PhotometricLoss loss;
    loss.set_dssim_value(kDissimilarity_);
    return loss;
  }
};

class RasterizerWithDeviceLoss final : public phase::test_support::HostTrainingRasterizer {
 public:
  std::string backend_name() const override { return "device_loss"; }
  std::unique_ptr<ports::PhotometricLossCalculator> CreatePhotometricLossCalculator() override {
    ++created;
    return std::make_unique<FixedDissimilarityLoss>();
  }

  int created = 0;
};

TEST(RenderQualityEvaluator, ARasterizerLossCalculatorMeasuresTheStructure) {
  const domain::frame::PinholeCamera camera = geometry::test_support::MakeCamera(40, 30, 35.0f);
  const domain::splat::GaussianSet gaussians =
      geometry::test_support::GenerateRandomScene(camera, 20, 1, 7);
  const domain::splat::RenderSettings settings = geometry::test_support::MakeSettings(camera);
  std::vector<domain::frame::OptimizationView> views(2);
  for (auto& view : views) {
    view.set_camera(camera);
    view.image() = RenderCodes(gaussians, camera, settings);
  }
  RasterizerWithDeviceLoss rasterizer;
  cache::ViewImageCache view_image_cache;
  const RenderQualityEvaluation evaluation =
      *RenderQualityEvaluator::Run(gaussians, views, rasterizer, view_image_cache);
  EXPECT_EQ(rasterizer.created, 1);
  EXPECT_DOUBLE_EQ(evaluation.mean_structural_similarity(),
                   1.0 - 2.0 * FixedDissimilarityLoss::kDissimilarity_);
  const RenderQualityEvaluation psnr_only =
      *RenderQualityEvaluator::Run(gaussians, views, rasterizer, view_image_cache, false);
  EXPECT_EQ(rasterizer.created, 1);
  EXPECT_EQ(psnr_only.mean_peak_signal_to_noise_ratio(),
            evaluation.mean_peak_signal_to_noise_ratio());
}

}  // namespace phase::core::module
