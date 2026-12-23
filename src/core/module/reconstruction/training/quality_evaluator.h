#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_QUALITY_EVALUATOR_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_QUALITY_EVALUATOR_H_

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/module/reconstruction/training/render_quality_evaluator.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/optimization_view.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::module {

enum class QualityEvaluationFailure { kNone, kNoViews, kEmptyGaussians, kEvaluationFailed };

class QualityEvaluation {
 public:
  const std::vector<std::size_t>& view_indices() const;
  std::vector<std::size_t>& view_indices();
  void set_view_indices(const std::vector<std::size_t>& view_indices);
  const std::vector<std::string>& view_names() const;
  std::vector<std::string>& view_names();
  void set_view_names(const std::vector<std::string>& view_names);
  const std::shared_ptr<RenderQualityEvaluation>& evaluation() const;
  void set_evaluation(std::shared_ptr<RenderQualityEvaluation> evaluation);
  const std::string& rasterizer_backend() const;
  void set_rasterizer_backend(const std::string& rasterizer_backend);
  QualityEvaluationFailure failure() const;
  void set_failure(QualityEvaluationFailure failure);

 private:
  std::vector<std::size_t> view_indices_;
  std::vector<std::string> view_names_;
  std::shared_ptr<RenderQualityEvaluation> evaluation_;
  std::string rasterizer_backend_;
  QualityEvaluationFailure failure_ = QualityEvaluationFailure::kNone;
};

class QualityEvaluator {
 public:
  static QualityEvaluation Run(const domain::splat::GaussianSet& gaussians,
                               const std::vector<domain::frame::OptimizationView>& views,
                               const std::vector<std::string>& image_names, int every_nth,
                               std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
                               cache::ViewImageCache& view_image_cache);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_QUALITY_EVALUATOR_H_
