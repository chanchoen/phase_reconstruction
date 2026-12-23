#include "core/module/reconstruction/training/gaussian_scene_optimizer.h"

#include <utility>

#include "core/module/reconstruction/training/gaussian_set_trainer.h"

namespace phase::core::module {

std::shared_ptr<SceneOptimizationResult> GaussianSceneOptimizer::Run(
    const domain::splat::GaussianSet& initial_gaussians,
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings,
    std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
    std::shared_ptr<cache::ViewImageCache> view_image_cache, std::stop_token stop_token,
    std::shared_ptr<ports::ProgressReporter> progress_reporter,
    ports::OptimizationProgressReporter* iteration_reporter) {
  return GaussianSetTrainer::Run(LimitShDegree(initial_gaussians, settings.max_sh_degree()), views,
                                 settings, std::move(rasterizer), std::move(view_image_cache),
                                 std::move(stop_token), std::move(progress_reporter),
                                 iteration_reporter);
}

domain::splat::GaussianSet GaussianSceneOptimizer::LimitShDegree(
    const domain::splat::GaussianSet& gaussians, int max_sh_degree) {
  if (gaussians.sh_degree() <= max_sh_degree || max_sh_degree < 0) {
    return gaussians;
  }
  domain::splat::GaussianSet limited = gaussians;
  const Eigen::Index columns = domain::splat::GaussianSet::ShColumnCount(max_sh_degree);
  limited.sh_coefficients() = Eigen::MatrixXf(gaussians.sh_coefficients().leftCols(columns));
  limited.set_sh_degree(max_sh_degree);
  return limited;
}

}  // namespace phase::core::module
