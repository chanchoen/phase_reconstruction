#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_RENDER_QUALITY_EVALUATOR_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_RENDER_QUALITY_EVALUATOR_H_

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/cache/view_image_cache.h"
#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/geometry/splatting/rasterization_input_validator.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"

namespace phase::core::module {

class RenderQualityViewMetrics {
 public:
  double peak_signal_to_noise_ratio() const;
  void set_peak_signal_to_noise_ratio(double peak_signal_to_noise_ratio);
  double structural_similarity() const;
  void set_structural_similarity(double structural_similarity);

 private:
  double peak_signal_to_noise_ratio_ = 0.0;
  double structural_similarity_ = 0.0;
};

enum class RenderQualityEvaluationFailure {
  kNoViews,
  kInvalidGaussians,
  kRenderRejected,
  kViewWithoutTarget,
  kUnreadableTarget,
  kImageSizeMismatch,
};

class RenderQualityEvaluation {
 public:
  const std::vector<RenderQualityViewMetrics>& views() const;
  std::vector<RenderQualityViewMetrics>& views();
  void set_views(const std::vector<RenderQualityViewMetrics>& views);
  double mean_peak_signal_to_noise_ratio() const;
  void set_mean_peak_signal_to_noise_ratio(double mean_peak_signal_to_noise_ratio);
  double mean_structural_similarity() const;
  void set_mean_structural_similarity(double mean_structural_similarity);
  const std::optional<RenderQualityEvaluationFailure>& failure() const;
  void set_failure(const std::optional<RenderQualityEvaluationFailure>& failure);
  std::size_t failure_view_index() const;
  void set_failure_view_index(std::size_t failure_view_index);
  const std::optional<geometry::RasterizationInputFailure>& render_failure() const;
  void set_render_failure(const std::optional<geometry::RasterizationInputFailure>& render_failure);

 private:
  std::vector<RenderQualityViewMetrics> views_;
  double mean_peak_signal_to_noise_ratio_ = 0.0;
  double mean_structural_similarity_ = 0.0;
  std::optional<RenderQualityEvaluationFailure> failure_;
  std::size_t failure_view_index_ = 0;
  std::optional<geometry::RasterizationInputFailure> render_failure_;
};

class RenderQualityEvaluator {
 public:
  static std::shared_ptr<RenderQualityEvaluation> Run(
      const domain::splat::GaussianSet& gaussians,
      const std::vector<domain::frame::OptimizationView>& views,
      ports::SplatTrainingRasterizer& rasterizer, cache::ViewImageCache& view_image_cache,
      bool measures_structural_similarity = true);

 private:
  static std::shared_ptr<RenderQualityEvaluation> Reject(RenderQualityEvaluationFailure failure,
                                                         std::size_t view_index);
  static domain::frame::RenderedImage ClampImage(const domain::frame::RenderedImage& image);
  static std::optional<double> StructuralDissimilarity(
      const domain::frame::RenderedImage& rendered, const domain::frame::RenderedImage& target,
      ports::PhotometricLossCalculator* device_loss);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_RENDER_QUALITY_EVALUATOR_H_
