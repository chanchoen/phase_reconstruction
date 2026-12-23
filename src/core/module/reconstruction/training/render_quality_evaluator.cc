#include "core/module/reconstruction/training/render_quality_evaluator.h"

#include <memory>
#include <optional>

#include "core/geometry/metric/image_metric_calculator.h"

namespace phase::core::module {

double RenderQualityViewMetrics::peak_signal_to_noise_ratio() const {
  return peak_signal_to_noise_ratio_;
}

void RenderQualityViewMetrics::set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio) {
  peak_signal_to_noise_ratio_ = peak_signal_to_noise_ratio;
}

double RenderQualityViewMetrics::structural_similarity() const {
  return structural_similarity_;
}

void RenderQualityViewMetrics::set_structural_similarity(double structural_similarity) {
  structural_similarity_ = structural_similarity;
}

const std::vector<RenderQualityViewMetrics>& RenderQualityEvaluation::views() const {
  return views_;
}

std::vector<RenderQualityViewMetrics>& RenderQualityEvaluation::views() {
  return views_;
}

void RenderQualityEvaluation::set_views(const std::vector<RenderQualityViewMetrics>& views) {
  views_ = views;
}

double RenderQualityEvaluation::mean_peak_signal_to_noise_ratio() const {
  return mean_peak_signal_to_noise_ratio_;
}

void RenderQualityEvaluation::set_mean_peak_signal_to_noise_ratio(
    double mean_peak_signal_to_noise_ratio) {
  mean_peak_signal_to_noise_ratio_ = mean_peak_signal_to_noise_ratio;
}

double RenderQualityEvaluation::mean_structural_similarity() const {
  return mean_structural_similarity_;
}

void RenderQualityEvaluation::set_mean_structural_similarity(double mean_structural_similarity) {
  mean_structural_similarity_ = mean_structural_similarity;
}

const std::optional<RenderQualityEvaluationFailure>& RenderQualityEvaluation::failure() const {
  return failure_;
}

void RenderQualityEvaluation::set_failure(
    const std::optional<RenderQualityEvaluationFailure>& failure) {
  failure_ = failure;
}

std::size_t RenderQualityEvaluation::failure_view_index() const {
  return failure_view_index_;
}

void RenderQualityEvaluation::set_failure_view_index(std::size_t failure_view_index) {
  failure_view_index_ = failure_view_index;
}

const std::optional<geometry::RasterizationInputFailure>& RenderQualityEvaluation::render_failure()
    const {
  return render_failure_;
}

void RenderQualityEvaluation::set_render_failure(
    const std::optional<geometry::RasterizationInputFailure>& render_failure) {
  render_failure_ = render_failure;
}

std::shared_ptr<RenderQualityEvaluation> RenderQualityEvaluator::Run(
    const domain::splat::GaussianSet& gaussians,
    const std::vector<domain::frame::OptimizationView>& views,
    ports::SplatTrainingRasterizer& rasterizer, cache::ViewImageCache& view_image_cache,
    bool measures_structural_similarity) {
  if (views.empty()) {
    return Reject(RenderQualityEvaluationFailure::kNoViews, 0);
  }
  if (!gaussians.IsValid()) {
    return Reject(RenderQualityEvaluationFailure::kInvalidGaussians, 0);
  }
  const std::unique_ptr<ports::PhotometricLossCalculator> device_loss =
      measures_structural_similarity ? rasterizer.CreatePhotometricLossCalculator() : nullptr;
  std::shared_ptr<RenderQualityEvaluation> evaluation = std::make_shared<RenderQualityEvaluation>();
  std::vector<RenderQualityViewMetrics>& view_metrics = evaluation->views();
  view_metrics.reserve(views.size());
  for (std::size_t view_index = 0; view_index < views.size(); ++view_index) {
    const domain::frame::OptimizationView& view = views[view_index];
    const domain::frame::PinholeCamera& camera = view.camera();
    domain::splat::RenderSettings render_settings;
    render_settings.set_image_width(camera.width());
    render_settings.set_image_height(camera.height());
    const std::optional<ports::SplatRasterizerForwardResult> forward =
        rasterizer.Forward(gaussians, camera, render_settings);
    if (!forward.has_value()) {
      std::shared_ptr<RenderQualityEvaluation> rejected =
          Reject(RenderQualityEvaluationFailure::kRenderRejected, view_index);
      rejected->set_render_failure(
          geometry::RasterizationInputValidator::Run(gaussians, camera, render_settings)
              .value_or(geometry::RasterizationInputFailure::kSettingsOutOfRange));
      return rejected;
    }
    const std::optional<domain::frame::RenderedImage> target = view_image_cache.Target(view);
    if (!target.has_value()) {
      return Reject(view.image().source() == nullptr
                        ? RenderQualityEvaluationFailure::kViewWithoutTarget
                        : RenderQualityEvaluationFailure::kUnreadableTarget,
                    view_index);
    }
    const domain::frame::RenderedImage rendered = ClampImage(forward->image());
    const std::optional<geometry::ImageMetrics> image_metrics =
        geometry::ImageMetricCalculator::Run(rendered, *target);
    if (!image_metrics.has_value()) {
      return Reject(RenderQualityEvaluationFailure::kImageSizeMismatch, view_index);
    }
    const std::optional<double> dssim =
        measures_structural_similarity
            ? StructuralDissimilarity(rendered, *target, device_loss.get())
            : std::nullopt;
    if (measures_structural_similarity && !dssim.has_value()) {
      return Reject(RenderQualityEvaluationFailure::kImageSizeMismatch, view_index);
    }
    RenderQualityViewMetrics metrics;
    metrics.set_peak_signal_to_noise_ratio(image_metrics->peak_signal_to_noise_ratio());
    metrics.set_structural_similarity(dssim.has_value() ? 1.0 - 2.0 * *dssim : 0.0);
    view_metrics.push_back(metrics);
  }
  const double count = static_cast<double>(view_metrics.size());
  double mean_peak_signal_to_noise_ratio = 0.0;
  double mean_structural_similarity = 0.0;
  for (const auto& metrics : view_metrics) {
    mean_peak_signal_to_noise_ratio += metrics.peak_signal_to_noise_ratio() / count;
    mean_structural_similarity += metrics.structural_similarity() / count;
  }
  evaluation->set_mean_peak_signal_to_noise_ratio(mean_peak_signal_to_noise_ratio);
  evaluation->set_mean_structural_similarity(mean_structural_similarity);
  return evaluation;
}

std::optional<double> RenderQualityEvaluator::StructuralDissimilarity(
    const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target,
    ports::PhotometricLossCalculator* device_loss) {
  if (!rendered.IsComparableTo(target)) {
    return std::nullopt;
  }
  return device_loss->Run(rendered, target).dssim_value();
}

std::shared_ptr<RenderQualityEvaluation> RenderQualityEvaluator::Reject(
    RenderQualityEvaluationFailure failure, std::size_t view_index) {
  std::shared_ptr<RenderQualityEvaluation> rejected = std::make_shared<RenderQualityEvaluation>();
  rejected->set_failure(failure);
  rejected->set_failure_view_index(view_index);
  return rejected;
}

domain::frame::RenderedImage RenderQualityEvaluator::ClampImage(
    const domain::frame::RenderedImage& image) {
  domain::frame::RenderedImage clamped;
  clamped.red() = image.red().cwiseMax(0.0f).cwiseMin(1.0f);
  clamped.green() = image.green().cwiseMax(0.0f).cwiseMin(1.0f);
  clamped.blue() = image.blue().cwiseMax(0.0f).cwiseMin(1.0f);
  clamped.set_alpha(image.alpha());
  return clamped;
}

}  // namespace phase::core::module
