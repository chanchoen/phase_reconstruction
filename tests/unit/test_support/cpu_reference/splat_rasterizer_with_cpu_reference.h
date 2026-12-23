#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_RASTERIZER_WITH_CPU_REFERENCE_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_RASTERIZER_WITH_CPU_REFERENCE_H_

#include <memory>
#include <optional>
#include <string>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/render_settings.h"

namespace phase::infrastructure::rendering {
class SplatRasterizerWithCpuReference final : public core::ports::SplatRasterizerBackend {
 public:
  std::string backend_name() const override { return "cpu"; }
  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override { return {}; }
  core::ports::SplatRasterizerWorkload last_workload() const override { return {}; }
  void ReleaseCachedMemory() override {}
  bool BindResidentParameters(core::ports::GaussianParameterUpdater*) override { return false; }
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardOnDevice(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return Forward(gaussians, camera, settings);
  }
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardGiven(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return Forward(gaussians, camera, settings);
  }

  std::shared_ptr<domain::splat::SplatContributions> Contributions(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data) override;

  std::optional<core::ports::SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override;

  std::optional<domain::splat::GaussianSetGradients> Backward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
      const domain::frame::RenderedImage& image_gradient);

  std::unique_ptr<core::ports::PhotometricLossCalculator> CreatePhotometricLossCalculator()
      override;
  std::unique_ptr<core::ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override;
  std::optional<core::ports::SplatRasterizerLossAndBackwardResult> LossAndBackward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
      const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight) override;

 private:
  [[noreturn]] static void ThrowTraining();

  struct ReferenceCache;

  static std::optional<domain::splat::GaussianSetGradients> ToResult(
      std::shared_ptr<domain::splat::GaussianSetGradients> gradients);
};

}  // namespace phase::infrastructure::rendering

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_RASTERIZER_WITH_CPU_REFERENCE_H_
