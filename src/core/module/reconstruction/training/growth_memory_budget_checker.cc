#include "core/module/reconstruction/training/growth_memory_budget_checker.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/util/memory_budget/mebibyte_text_calculator.h"

namespace phase::core::module {

GrowthMemoryBudgetChecker::GrowthMemoryBudgetChecker(
    const std::vector<domain::frame::OptimizationView>& views,
    const domain::splat::OptimizationSettings& settings,
    const ports::SplatTrainingRasterizer& rasterizer, const cache::ViewImageCache& view_image_cache)
    : views_(views),
      settings_(settings),
      rasterizer_(rasterizer),
      view_image_cache_(view_image_cache) {}

void GrowthMemoryBudgetChecker::Run(int iteration, const domain::splat::GaussianSet& gaussians,
                                    int max_gaussian_count, OptimizationMemoryState* state) const {
  if (state->budget().bytes() == 0) {
    return;
  }
  const std::size_t count = static_cast<std::size_t>(gaussians.size());
  const std::size_t grown_count = static_cast<std::size_t>(std::max(max_gaussian_count, 0));
  if (grown_count <= count) {
    return;
  }
  const ports::SplatRasterizerWorkload workload = rasterizer_.last_workload();
  const geometry::OptimizationMemoryEstimate estimate =
      geometry::OptimizationMemoryEstimateCalculator::Run(gaussians, views_, settings_,
                                                          CalculateBackend(*state, workload),
                                                          view_image_cache_.budget_bytes());
  const GrowthProjection projection =
      ProjectGrowth(estimate, workload, count, grown_count, state->budget().covers_host_memory());
  if (projection.projected_bytes <= state->budget().bytes()) {
    return;
  }
  const std::size_t cap = CalculateMemoryCap(estimate, projection, state->budget());
  LowerMemoryCap(cap, state);
  if (!state->is_growth_memory_warned()) {
    WarnAboutGrowth(iteration, workload, projection, cap, state);
  }
}

geometry::OptimizationMemoryBackend GrowthMemoryBudgetChecker::CalculateBackend(
    const OptimizationMemoryState& state, const ports::SplatRasterizerWorkload& workload) {
  geometry::OptimizationMemoryBackend backend = state.backend();
  backend.set_tile_entries_per_gaussian(workload.max_tile_entries_per_gaussian());
  return backend;
}

GrowthMemoryBudgetChecker::GrowthProjection GrowthMemoryBudgetChecker::ProjectGrowth(
    const geometry::OptimizationMemoryEstimate& estimate,
    const ports::SplatRasterizerWorkload& workload, std::size_t count, std::size_t grown_count,
    bool covers_host_memory) {
  GrowthProjection projection;
  projection.count = count;
  projection.grown_count = grown_count;
  projection.modelled_bytes = estimate.RequiredBytesAt(grown_count, covers_host_memory);
  projection.projected_bytes = projection.modelled_bytes;
  if (workload.device_allocated_bytes() > 0) {
    const std::size_t host_part = estimate.RequiredBytesAt(grown_count, covers_host_memory) -
                                  estimate.RequiredBytesAt(grown_count, false);
    const std::size_t device_growth =
        estimate.RequiredBytesAt(grown_count, false) - estimate.RequiredBytesAt(count, false);
    projection.projected_bytes = std::max(
        projection.projected_bytes, workload.device_allocated_bytes() + device_growth + host_part);
  }
  return projection;
}

std::size_t GrowthMemoryBudgetChecker::CalculateMemoryCap(
    const geometry::OptimizationMemoryEstimate& estimate, const GrowthProjection& projection,
    const domain::splat::SplatRasterizerMemoryBudget& budget) {
  const std::size_t unexplained = projection.projected_bytes - projection.modelled_bytes;
  const std::size_t largest_count =
      budget.bytes() > unexplained ? estimate.LargestGaussianCountWithin(
                                         budget.bytes() - unexplained, budget.covers_host_memory())
                                   : 0;
  return std::max(largest_count, projection.count);
}

void GrowthMemoryBudgetChecker::LowerMemoryCap(std::size_t cap, OptimizationMemoryState* state) {
  state->set_memory_cap_count(
      state->memory_cap_count() == 0 ? cap : std::min(state->memory_cap_count(), cap));
}

void GrowthMemoryBudgetChecker::WarnAboutGrowth(int iteration,
                                                const ports::SplatRasterizerWorkload& workload,
                                                const GrowthProjection& projection, std::size_t cap,
                                                OptimizationMemoryState* state) {
  state->set_is_growth_memory_warned(true);
  std::string warning =
      CalculateGrowthWarning(iteration, workload, projection, state->budget().bytes());
  warning += " A Gaussian cap of at most " + std::to_string(cap) + " fits; growth stops there.";
  state->set_growth_suggested_count(cap);
  state->growth_warnings().push_back(std::move(warning));
}

std::string GrowthMemoryBudgetChecker::CalculateGrowthWarning(
    int iteration, const ports::SplatRasterizerWorkload& workload,
    const GrowthProjection& projection, std::size_t budget_bytes) {
  return "Before growing to " + std::to_string(projection.grown_count) +
         " Gaussians at iteration " + std::to_string(iteration) +
         ", the scene optimization needs an estimated " +
         util::MebibyteTextCalculator::Run(projection.projected_bytes) + " MiB (measured " +
         std::to_string(static_cast<long long>(workload.max_tile_entries_per_gaussian())) +
         " tile entries per Gaussian, device allocation " +
         util::MebibyteTextCalculator::Run(workload.device_allocated_bytes()) +
         " MiB), more than its " + util::MebibyteTextCalculator::Run(budget_bytes) +
         " MiB memory budget.";
}

}  // namespace phase::core::module
