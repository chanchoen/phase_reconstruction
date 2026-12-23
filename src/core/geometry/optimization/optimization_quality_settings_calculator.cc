#include "core/geometry/optimization/optimization_quality_settings_calculator.h"

#include <algorithm>
#include <limits>

namespace phase::core::geometry {

domain::splat::OptimizationSettings OptimizationQualitySettingsCalculator::Run(
    domain::splat::OptimizationQuality quality, std::size_t view_count,
    std::size_t iterations_per_view, const domain::splat::OptimizationSettings& settings) {
  const OptimizationQualityPreset preset = CalculatePreset(quality);
  domain::splat::OptimizationSettings quality_settings = settings;
  quality_settings.set_max_iterations(
      CalculateIterations(preset.min_iterations, view_count, iterations_per_view));
  quality_settings.set_max_gaussian_count(preset.max_gaussian_count);
  quality_settings.set_max_sh_degree(preset.max_sh_degree);
  return quality_settings;
}

OptimizationQualitySettingsCalculator::OptimizationQualityPreset
OptimizationQualitySettingsCalculator::CalculatePreset(domain::splat::OptimizationQuality quality) {
  switch (quality) {
    case domain::splat::OptimizationQuality::kDraft:
      return {kDraftMinIterations_, kDraftGaussianCount_, kDraftShDegree_};
    case domain::splat::OptimizationQuality::kHigh:
      return {kHighMinIterations_, kHighGaussianCount_, domain::splat::GaussianSet::kMaxShDegree_};
    case domain::splat::OptimizationQuality::kStandard:
      break;
  }
  return {kStandardMinIterations_, kStandardGaussianCount_,
          domain::splat::GaussianSet::kMaxShDegree_};
}

int OptimizationQualitySettingsCalculator::CalculateIterations(std::size_t min_iterations,
                                                               std::size_t view_count,
                                                               std::size_t iterations_per_view) {
  const std::size_t most = static_cast<std::size_t>(std::numeric_limits<int>::max());
  if (iterations_per_view != 0 && view_count > most / iterations_per_view) {
    return static_cast<int>(most);
  }
  return static_cast<int>(
      std::min(std::max(min_iterations, iterations_per_view * view_count), most));
}

}  // namespace phase::core::geometry
