#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_SCENE_OPTIMIZER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_SCENE_OPTIMIZER_H_

#include <memory>
#include <stop_token>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/optimization_progress_reporter.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/optimization_view.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::module {
class GaussianSceneOptimizer {
 public:
  static std::shared_ptr<SceneOptimizationResult> Run(
      const domain::splat::GaussianSet& initial_gaussians,
      const std::vector<domain::frame::OptimizationView>& views,
      const domain::splat::OptimizationSettings& settings,
      std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
      std::shared_ptr<cache::ViewImageCache> view_image_cache, std::stop_token stop_token = {},
      std::shared_ptr<ports::ProgressReporter> progress_reporter =
          std::make_shared<ports::NullProgressReporter>(),
      ports::OptimizationProgressReporter* iteration_reporter = nullptr);

 private:
  static domain::splat::GaussianSet LimitShDegree(const domain::splat::GaussianSet& gaussians,
                                                  int max_sh_degree);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_SCENE_OPTIMIZER_H_
