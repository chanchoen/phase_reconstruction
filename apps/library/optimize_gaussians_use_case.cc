#include "apps/library/optimize_gaussians_use_case.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "core/geometry/optimization/optimization_quality_settings_calculator.h"
#include "core/module/reconstruction/training/gaussian_scene_optimizer.h"
#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "core/ports/reconstruction/splat_rasterizer_backend.h"

namespace phase::apps::library {

std::shared_ptr<const domain::splat::GaussianSet> OptimizeGaussiansUseCase::Run(
    domain::splat::OptimizationQuality quality, std::size_t iterations_per_view,
    const domain::splat::GaussianSet& initial,
    const std::vector<domain::frame::OptimizationView>& views,
    core::ports::SplatRasterizerFactory& rasterizer_factory,
    std::shared_ptr<core::cache::ViewImageCache> view_image_cache,
    std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token) {
  const std::shared_ptr<core::ports::SplatRasterizerBackend> rasterizer =
      rasterizer_factory.Create();
  if (rasterizer == nullptr) {
    throw std::runtime_error(kNoDeviceMessage_);
  }
  const domain::splat::OptimizationSettings settings =
      core::geometry::OptimizationQualitySettingsCalculator::Run(
          quality, views.size(), iterations_per_view, domain::splat::OptimizationSettings());
  const std::shared_ptr<core::module::SceneOptimizationResult> optimized =
      core::module::GaussianSceneOptimizer::Run(initial, views, settings, rasterizer,
                                                std::move(view_image_cache), stop_token,
                                                std::move(progress));
  if (optimized == nullptr) {
    throw std::runtime_error("Training stopped: no result");
  }
  if (optimized->stop() == core::module::SceneOptimizationStop::kCancelled) {
    return nullptr;
  }
  if (optimized->stop() != core::module::SceneOptimizationStop::kCompleted) {
    throw std::runtime_error("Training stopped: " + optimized->stop_message());
  }
  return std::shared_ptr<const domain::splat::GaussianSet>(optimized, &optimized->gaussians());
}

}  // namespace phase::apps::library
