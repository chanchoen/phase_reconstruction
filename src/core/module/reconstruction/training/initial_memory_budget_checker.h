#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_INITIAL_MEMORY_BUDGET_CHECKER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_INITIAL_MEMORY_BUDGET_CHECKER_H_

#include <cstddef>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"
#include "core/module/reconstruction/training/optimization_memory_state.h"
#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/optimization_view.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"
#include "domain/splat/rasterizer_memory_budget.h"

namespace phase::core::module {

class InitialMemoryBudgetChecker {
 public:
  static constexpr const char* kGaussianCapSuggested_ = "gaussian_cap_suggested";
  static constexpr const char* kInitialDoesNotFit_ = "initial_does_not_fit";

  InitialMemoryBudgetChecker(const std::vector<domain::frame::OptimizationView>& views,
                             const ports::SplatTrainingRasterizer& rasterizer,
                             const cache::ViewImageCache& view_image_cache);

  OptimizationMemoryState Run(const domain::splat::GaussianSet& initial_gaussians,
                              const domain::splat::OptimizationSettings& settings,
                              SceneOptimizationResult* result) const;

 private:
  domain::splat::SplatRasterizerMemoryBudget CalculateInitialBudget(
      const domain::splat::OptimizationSettings& settings) const;
  void EstimateInitialMemory(const domain::splat::GaussianSet& initial_gaussians,
                             const domain::splat::OptimizationSettings& settings,
                             const domain::splat::SplatRasterizerMemoryBudget& budget,
                             SceneOptimizationResult* result) const;
  geometry::OptimizationMemoryBackend CalculateBackend() const;
  static void WarnAboutInitialMemory(const domain::splat::SplatRasterizerMemoryBudget& budget,
                                     std::size_t initial_count, SceneOptimizationResult* result);
  static std::string CalculateInitialWarning(std::size_t required_bytes,
                                             const geometry::OptimizationMemoryEstimate& estimate,
                                             std::size_t budget_bytes);
  OptimizationMemoryState AdoptBudget(const SceneOptimizationResult& result) const;

  const std::vector<domain::frame::OptimizationView>& views_;
  const ports::SplatTrainingRasterizer& rasterizer_;
  const cache::ViewImageCache& view_image_cache_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_INITIAL_MEMORY_BUDGET_CHECKER_H_
