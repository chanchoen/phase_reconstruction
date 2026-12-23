#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

#include <stdexcept>
#include <utility>

#include "test_support/cpu_reference/photometric_loss_calculator_with_cpu_reference.h"
#include "test_support/cpu_reference/splat_backward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference/splat_contribution_accumulator.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"

namespace phase::infrastructure::rendering {

struct SplatRasterizerWithCpuReference::ReferenceCache final
    : public core::ports::SplatRasterizerCache {
  domain::splat::RasterizationCache cache;
};

std::shared_ptr<domain::splat::SplatContributions> SplatRasterizerWithCpuReference::Contributions(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings,
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
    const domain::splat::SplatContributionRowData& row_data) {
  return core::geometry::SplatContributionAccumulator::Run(gaussians, camera, settings, label_image,
                                                           row_data);
}

std::optional<core::ports::SplatRasterizerForwardResult> SplatRasterizerWithCpuReference::Forward(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  std::shared_ptr<ReferenceCache> reference_cache = std::make_shared<ReferenceCache>();
  const std::shared_ptr<domain::frame::RenderedImage> image =
      core::geometry::SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings,
                                                             &reference_cache->cache);
  if (image == nullptr) {
    return std::nullopt;
  }
  core::ports::SplatRasterizerForwardResult result;
  result.image() = std::move(*image);
  result.set_cache(std::move(reference_cache));
  return result;
}

std::optional<domain::splat::GaussianSetGradients> SplatRasterizerWithCpuReference::Backward(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings,
    std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
    const domain::frame::RenderedImage& image_gradient) {
  if (cache == nullptr) {
    return ToResult(core::geometry::SplatBackwardRasterizerWithSorting::Run(
        gaussians, camera, settings, image_gradient));
  }
  const ReferenceCache* reference_cache = dynamic_cast<const ReferenceCache*>(cache.get());
  if (reference_cache == nullptr) {
    return std::nullopt;
  }
  return ToResult(core::geometry::SplatBackwardRasterizerWithSorting::Run(
      gaussians, camera, settings, reference_cache->cache, image_gradient));
}

std::optional<domain::splat::GaussianSetGradients> SplatRasterizerWithCpuReference::ToResult(
    std::shared_ptr<domain::splat::GaussianSetGradients> gradients) {
  if (gradients == nullptr) {
    return std::nullopt;
  }
  return std::move(*gradients);
}

std::unique_ptr<core::ports::PhotometricLossCalculator>
SplatRasterizerWithCpuReference::CreatePhotometricLossCalculator() {
  return std::make_unique<PhotometricLossCalculatorWithCpuReference>();
}

std::unique_ptr<core::ports::GaussianParameterUpdater>
SplatRasterizerWithCpuReference::CreateGaussianParameterUpdater() {
  ThrowTraining();
}

std::optional<core::ports::SplatRasterizerLossAndBackwardResult>
SplatRasterizerWithCpuReference::LossAndBackward(
    const domain::splat::GaussianSet&, const domain::frame::PinholeCamera&,
    const domain::splat::RenderSettings&, std::shared_ptr<const core::ports::SplatRasterizerCache>,
    const domain::frame::RgbImage&, const domain::frame::LossWeightPlane&) {
  ThrowTraining();
}

void SplatRasterizerWithCpuReference::ThrowTraining() {
  throw std::logic_error("The CPU reference rasterizer does not train; training runs on Vulkan.");
}

}  // namespace phase::infrastructure::rendering
