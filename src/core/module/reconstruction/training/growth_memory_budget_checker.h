#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_GROWTH_MEMORY_BUDGET_CHECKER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_GROWTH_MEMORY_BUDGET_CHECKER_H_

#include <cstddef>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"
#include "core/module/reconstruction/training/optimization_memory_state.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/optimization_view.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"
#include "domain/splat/rasterizer_memory_budget.h"

namespace phase::core::module {
class GrowthMemoryBudgetChecker {
 public:
  GrowthMemoryBudgetChecker(const std::vector<domain::frame::OptimizationView>& views,
                            const domain::splat::OptimizationSettings& settings,
                            const ports::SplatTrainingRasterizer& rasterizer,
                            const cache::ViewImageCache& view_image_cache);

  void Run(int iteration, const domain::splat::GaussianSet& gaussians, int max_gaussian_count,
           OptimizationMemoryState* state) const;

 private:
  struct GrowthProjection {
    std::size_t count = 0;
    std::size_t grown_count = 0;
    std::size_t modelled_bytes = 0;
    std::size_t projected_bytes = 0;
  };

  static geometry::OptimizationMemoryBackend CalculateBackend(
      const OptimizationMemoryState& state, const ports::SplatRasterizerWorkload& workload);
  static GrowthProjection ProjectGrowth(const geometry::OptimizationMemoryEstimate& estimate,
                                        const ports::SplatRasterizerWorkload& workload,
                                        std::size_t count, std::size_t grown_count,
                                        bool covers_host_memory);
  static std::size_t CalculateMemoryCap(const geometry::OptimizationMemoryEstimate& estimate,
                                        const GrowthProjection& projection,
                                        const domain::splat::SplatRasterizerMemoryBudget& budget);
  static void LowerMemoryCap(std::size_t cap, OptimizationMemoryState* state);
  static void WarnAboutGrowth(int iteration, const ports::SplatRasterizerWorkload& workload,
                              const GrowthProjection& projection, std::size_t cap,
                              OptimizationMemoryState* state);
  static std::string CalculateGrowthWarning(int iteration,
                                            const ports::SplatRasterizerWorkload& workload,
                                            const GrowthProjection& projection,
                                            std::size_t budget_bytes);

  const std::vector<domain::frame::OptimizationView>& views_;
  const domain::splat::OptimizationSettings& settings_;
  const ports::SplatTrainingRasterizer& rasterizer_;
  const cache::ViewImageCache& view_image_cache_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_GROWTH_MEMORY_BUDGET_CHECKER_H_
