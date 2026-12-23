#include "core/module/reconstruction/training/quality_evaluator.h"

#include <utility>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::module {

const std::vector<std::size_t>& QualityEvaluation::view_indices() const {
  return view_indices_;
}

std::vector<std::size_t>& QualityEvaluation::view_indices() {
  return view_indices_;
}

void QualityEvaluation::set_view_indices(const std::vector<std::size_t>& view_indices) {
  view_indices_ = view_indices;
}

const std::vector<std::string>& QualityEvaluation::view_names() const {
  return view_names_;
}

std::vector<std::string>& QualityEvaluation::view_names() {
  return view_names_;
}

void QualityEvaluation::set_view_names(const std::vector<std::string>& view_names) {
  view_names_ = view_names;
}

const std::shared_ptr<RenderQualityEvaluation>& QualityEvaluation::evaluation() const {
  return evaluation_;
}

void QualityEvaluation::set_evaluation(std::shared_ptr<RenderQualityEvaluation> evaluation) {
  evaluation_ = std::move(evaluation);
}

const std::string& QualityEvaluation::rasterizer_backend() const {
  return rasterizer_backend_;
}

void QualityEvaluation::set_rasterizer_backend(const std::string& rasterizer_backend) {
  rasterizer_backend_ = rasterizer_backend;
}

QualityEvaluationFailure QualityEvaluation::failure() const {
  return failure_;
}

void QualityEvaluation::set_failure(QualityEvaluationFailure failure) {
  failure_ = failure;
}

QualityEvaluation QualityEvaluator::Run(const domain::splat::GaussianSet& gaussians,
                                        const std::vector<domain::frame::OptimizationView>& views,
                                        const std::vector<std::string>& image_names, int every_nth,
                                        std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
                                        cache::ViewImageCache& view_image_cache) {
  QualityEvaluation quality;
  if (views.empty()) {
    quality.set_failure(QualityEvaluationFailure::kNoViews);
    return quality;
  }
  if (gaussians.size() == 0) {
    quality.set_failure(QualityEvaluationFailure::kEmptyGaussians);
    return quality;
  }
  std::vector<domain::frame::OptimizationView> selected;
  for (std::size_t index = 0; index < views.size(); ++index) {
    if (every_nth > 1 && index % static_cast<std::size_t>(every_nth) != 0) {
      continue;
    }
    selected.push_back(views[index]);
    quality.view_indices().push_back(index);
    quality.view_names().push_back(index < image_names.size() ? image_names[index]
                                                              : "view_" + std::to_string(index));
  }
  quality.set_rasterizer_backend(rasterizer->backend_name());
  quality.set_evaluation(
      RenderQualityEvaluator::Run(gaussians, selected, *rasterizer, view_image_cache));
  if (quality.evaluation()->failure().has_value()) {
    quality.set_failure(QualityEvaluationFailure::kEvaluationFailed);
  }
  return quality;
}

}  // namespace phase::core::module
