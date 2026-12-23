#include "core/module/reconstruction/training/initial_memory_budget_checker.h"

#include <utility>

#include "core/util/memory_budget/mebibyte_text_calculator.h"

namespace phase::core::module {

InitialMemoryBudgetChecker::InitialMemoryBudgetChecker(
    const std::vector<domain::frame::OptimizationView>& views,
    const ports::SplatTrainingRasterizer& rasterizer, const cache::ViewImageCache& view_image_cache)
    : views_(views), rasterizer_(rasterizer), view_image_cache_(view_image_cache) {}

OptimizationMemoryState InitialMemoryBudgetChecker::Run(
    const domain::splat::GaussianSet& initial_gaussians,
    const domain::splat::OptimizationSettings& settings, SceneOptimizationResult* result) const {
  const domain::splat::SplatRasterizerMemoryBudget budget = CalculateInitialBudget(settings);
  EstimateInitialMemory(initial_gaussians, settings, budget, result);
  const std::size_t required = result->memory_estimate().RequiredBytes(budget.covers_host_memory());
  if (budget.bytes() != 0 && required > budget.bytes()) {
    result->set_memory_required_bytes(required);
    WarnAboutInitialMemory(budget, static_cast<std::size_t>(initial_gaussians.size()), result);
  }
  return AdoptBudget(*result);
}

domain::splat::SplatRasterizerMemoryBudget InitialMemoryBudgetChecker::CalculateInitialBudget(
    const domain::splat::OptimizationSettings& settings) const {
  if (settings.memory_budget_bytes() == 0) {
    return rasterizer_.memory_budget();
  }
  domain::splat::SplatRasterizerMemoryBudget budget;
  budget.set_bytes(settings.memory_budget_bytes());
  budget.set_covers_host_memory(true);
  return budget;
}

void InitialMemoryBudgetChecker::EstimateInitialMemory(
    const domain::splat::GaussianSet& initial_gaussians,
    const domain::splat::OptimizationSettings& settings,
    const domain::splat::SplatRasterizerMemoryBudget& budget,
    SceneOptimizationResult* result) const {
  const geometry::OptimizationMemoryBackend backend = CalculateBackend();
  result->memory_estimate() = geometry::OptimizationMemoryEstimateCalculator::Run(
      initial_gaussians, views_, settings, backend, view_image_cache_.budget_bytes());
  result->set_memory_budget_bytes(budget.bytes());
  result->set_memory_budget_covers_host(budget.covers_host_memory());
}

geometry::OptimizationMemoryBackend InitialMemoryBudgetChecker::CalculateBackend() const {
  geometry::OptimizationMemoryBackend backend;
  backend.set_tile_entry_bytes_bound(rasterizer_.memory_budget().tile_entry_bytes_bound());
  backend.set_tile_entries_per_gaussian(0.0);
  return backend;
}

void InitialMemoryBudgetChecker::WarnAboutInitialMemory(
    const domain::splat::SplatRasterizerMemoryBudget& budget, std::size_t initial_count,
    SceneOptimizationResult* result) {
  const std::size_t largest_count = result->memory_estimate().LargestGaussianCountWithin(
      budget.bytes(), budget.covers_host_memory());
  std::string warning = CalculateInitialWarning(result->memory_required_bytes(),
                                                result->memory_estimate(), budget.bytes());
  if (largest_count >= initial_count && largest_count > 0) {
    warning += " A Gaussian cap of at most " + std::to_string(largest_count) +
               " fits; growth stops there.";
    result->set_suggested_max_gaussian_count(largest_count);
    result->set_memory_warning_code(kGaussianCapSuggested_);
  } else {
    result->set_memory_warning_code(kInitialDoesNotFit_);
    warning += " Even the initial Gaussians do not fit; lower max_long_side or use fewer views.";
  }
  result->warnings().push_back(std::move(warning));
}

std::string InitialMemoryBudgetChecker::CalculateInitialWarning(
    std::size_t required_bytes, const geometry::OptimizationMemoryEstimate& estimate,
    std::size_t budget_bytes) {
  return "The scene optimization needs an estimated " +
         util::MebibyteTextCalculator::Run(required_bytes) + " MiB (views " +
         util::MebibyteTextCalculator::Run(estimate.view_bytes()) + " MiB, " +
         std::to_string(estimate.gaussian_count()) + " Gaussians), more than its " +
         util::MebibyteTextCalculator::Run(budget_bytes) + " MiB memory budget.";
}

OptimizationMemoryState InitialMemoryBudgetChecker::AdoptBudget(
    const SceneOptimizationResult& result) const {
  OptimizationMemoryState state;
  state.budget() = rasterizer_.memory_budget();
  state.budget().set_bytes(result.memory_budget_bytes());
  state.budget().set_covers_host_memory(result.memory_budget_covers_host());
  state.backend().set_tile_entry_bytes_bound(state.budget().tile_entry_bytes_bound());
  state.set_is_growth_memory_warned(!result.warnings().empty());
  state.set_memory_cap_count(result.suggested_max_gaussian_count());
  return state;
}

}  // namespace phase::core::module
