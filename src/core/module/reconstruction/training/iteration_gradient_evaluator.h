#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_GRADIENT_EVALUATOR_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_GRADIENT_EVALUATOR_H_

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/subset_selection/view_visit_scheduler.h"
#include "core/module/reconstruction/training/iteration_gradients.h"
#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"
#include "domain/splat/render_settings.h"

namespace phase::core::module {
class IterationGradientEvaluator {
 public:
  IterationGradientEvaluator(const std::vector<domain::frame::OptimizationView>& views,
                             const domain::splat::OptimizationSettings& settings,
                             std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
                             std::shared_ptr<cache::ViewImageCache> view_image_cache,
                             SceneOptimizationStageFailure* failure);

  std::optional<IterationGradients> Run(int iteration, const geometry::ViewVisit& visit,
                                        const domain::splat::GaussianSet& gaussians,
                                        const domain::frame::PinholeCamera& camera);

  static constexpr float kStructureMinOpacity_ = 0.1f;
  static constexpr float kStructureViewGradient_ = 0.00001f;

 private:
  std::optional<domain::frame::PinholeCamera> ScaleIterationCamera(
      int iteration, const domain::frame::PinholeCamera& full_camera) const;
  domain::splat::RenderSettings CalculateRenderSettings(
      int iteration, int sh_degree, const domain::frame::PinholeCamera& camera) const;
  std::optional<IterationGradients> CalculateLossAndGradients(
      int view_index, const domain::splat::GaussianSet& gaussians,
      const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& render_settings, const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight);
  void RecordRenderFailure(const domain::splat::GaussianSet& gaussians,
                           const domain::frame::PinholeCamera& camera,
                           const domain::splat::RenderSettings& settings);
  void RecordFailure(domain::splat::SceneOptimizationFailure failure);

  const std::vector<domain::frame::OptimizationView>& views_;
  const domain::splat::OptimizationSettings& settings_;
  std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer_;
  std::shared_ptr<cache::ViewImageCache> view_image_cache_;
  SceneOptimizationStageFailure* failure_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_ITERATION_GRADIENT_EVALUATOR_H_
