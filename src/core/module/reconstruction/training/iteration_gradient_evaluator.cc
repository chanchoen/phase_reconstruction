#include "core/module/reconstruction/training/iteration_gradient_evaluator.h"

#include <algorithm>
#include <utility>

#include "core/geometry/image/image_downsample_calculator_with_area_average.h"
#include "core/geometry/image/pinhole_camera_resolution_converter.h"
#include "core/geometry/metric/image_metric_calculator.h"
#include "core/geometry/optimization/structure_densification_schedule_calculator.h"
#include "core/geometry/optimization/training_schedule_calculator.h"
#include "core/geometry/splatting/rasterization_input_validator.h"

namespace phase::core::module {

IterationGradientEvaluator::IterationGradientEvaluator(
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings,
    std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
    std::shared_ptr<cache::ViewImageCache> view_image_cache, SceneOptimizationStageFailure* failure)
    : views_(views),
      settings_(settings),
      rasterizer_(std::move(rasterizer)),
      view_image_cache_(std::move(view_image_cache)),
      failure_(failure) {}

std::optional<IterationGradients> IterationGradientEvaluator::Run(
    int iteration, const geometry::ViewVisit& visit, const domain::splat::GaussianSet& gaussians,
    const domain::frame::PinholeCamera& camera) {
  const std::size_t view_slot = static_cast<std::size_t>(visit.view_index());
  const domain::frame::OptimizationView& view = views_[view_slot];
  const std::shared_ptr<const domain::frame::RgbImage> codes =
      view_image_cache_->ReadCodes(view.image());
  if (codes == nullptr) {
    failure_->set_view_index(view_slot);
    RecordFailure(view.image().source() == nullptr
                      ? domain::splat::SceneOptimizationFailure::kViewWithoutTarget
                      : domain::splat::SceneOptimizationFailure::kUnreadableTarget);
    return std::nullopt;
  }
  view_image_cache_->Prefetch(views_[static_cast<std::size_t>(visit.next_view_index())]);
  const std::optional<domain::frame::PinholeCamera> iteration_camera =
      ScaleIterationCamera(iteration, camera);
  if (!iteration_camera.has_value()) {
    RecordFailure(domain::splat::SceneOptimizationFailure::kInvalidViewTarget);
    return std::nullopt;
  }
  return CalculateLossAndGradients(
      visit.view_index(), gaussians, *iteration_camera,
      CalculateRenderSettings(iteration, gaussians.sh_degree(), *iteration_camera), *codes,
      view.loss_weight());
}

std::optional<domain::frame::PinholeCamera> IterationGradientEvaluator::ScaleIterationCamera(
    int iteration, const domain::frame::PinholeCamera& full_camera) const {
  const int long_side = geometry::TrainingScheduleCalculator::CalculateTrainingLongSide(
      settings_, full_camera, iteration);
  if (long_side >= std::max(full_camera.width(), full_camera.height())) {
    return full_camera;
  }
  const auto [rows, cols] = geometry::ImageDownsampleCalculatorWithAreaAverage::CalculateSize(
      full_camera.height(), full_camera.width(), long_side);
  return geometry::PinholeCameraResolutionConverter::Run(full_camera, static_cast<int>(cols),
                                                         static_cast<int>(rows));
}

domain::splat::RenderSettings IterationGradientEvaluator::CalculateRenderSettings(
    int iteration, int sh_degree, const domain::frame::PinholeCamera& camera) const {
  domain::splat::RenderSettings render_settings;
  render_settings.set_image_width(camera.width());
  render_settings.set_image_height(camera.height());
  render_settings.set_max_sh_degree(geometry::TrainingScheduleCalculator::CalculateActiveShDegree(
      settings_, sh_degree, iteration));
  const geometry::StructureDensificationEvents events =
      geometry::StructureDensificationScheduleCalculator::Run(settings_, iteration);
  render_settings.set_collects_densify_gradients(events.collects_gradients());
  render_settings.set_collects_removal_cost(events.collects_removal_cost());
  render_settings.set_scores_structure(events.scores_structure());
  render_settings.set_structure_min_opacity(kStructureMinOpacity_);
  render_settings.set_structure_view_gradient(kStructureViewGradient_);
  render_settings.set_structure_seed(static_cast<std::uint32_t>(iteration));
  render_settings.set_collects_camera_pose_gradient(settings_.enable_pose_refinement());
  return render_settings;
}

std::optional<IterationGradients> IterationGradientEvaluator::CalculateLossAndGradients(
    int view_index, const domain::splat::GaussianSet& gaussians,
    const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& render_settings, const domain::frame::RgbImage& codes,
    const domain::frame::LossWeightPlane& loss_weight) {
  std::optional<ports::SplatRasterizerForwardResult> forward =
      rasterizer_->ForwardOnDevice(gaussians, camera, render_settings);
  if (!forward.has_value()) {
    RecordRenderFailure(gaussians, camera, render_settings);
    return std::nullopt;
  }
  std::optional<ports::SplatRasterizerLossAndBackwardResult> step = rasterizer_->LossAndBackward(
      gaussians, camera, render_settings, forward->cache(), codes, loss_weight);
  if (!step.has_value()) {
    RecordFailure(domain::splat::SceneOptimizationFailure::kRasterizationCacheMismatch);
    return std::nullopt;
  }
  IterationGradients result;
  result.set_view_index(view_index);
  result.set_peak_signal_to_noise_ratio(
      geometry::ImageMetricCalculator::PeakSignalToNoiseRatio(step->loss().mean_squared_error()));
  result.loss() = std::move(step->loss());
  result.gradients() = std::move(step->gradients());
  return result;
}

void IterationGradientEvaluator::RecordRenderFailure(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  RecordFailure(domain::splat::SceneOptimizationFailure::kRenderRejected);
  failure_->set_render_failure(
      geometry::RasterizationInputValidator::Run(gaussians, camera, settings)
          .value_or(geometry::RasterizationInputFailure::kSettingsOutOfRange));
}

void IterationGradientEvaluator::RecordFailure(domain::splat::SceneOptimizationFailure failure) {
  failure_->set_failure(failure);
}

}  // namespace phase::core::module
