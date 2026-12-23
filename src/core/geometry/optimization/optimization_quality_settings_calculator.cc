#include "core/geometry/optimization/optimization_quality_settings_calculator.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace phase::core::geometry {

domain::splat::OptimizationSettings OptimizationQualitySettingsCalculator::Run(
    domain::splat::OptimizationQuality quality, std::size_t view_count,
    const domain::splat::OptimizationSettings& settings) {
  const OptimizationQualityPreset preset = CalculatePreset(quality);
  domain::splat::OptimizationSettings quality_settings = settings;
  quality_settings.set_max_iterations(CalculateIterations(preset.max_iterations, view_count));
  quality_settings.set_max_gaussian_count(preset.max_gaussian_count);
  quality_settings.set_max_sh_degree(preset.max_sh_degree);
  return quality_settings;
}

OptimizationQualitySettingsCalculator::OptimizationQualityPreset
OptimizationQualitySettingsCalculator::CalculatePreset(domain::splat::OptimizationQuality quality) {
  switch (quality) {
    case domain::splat::OptimizationQuality::kDraft:
      return {kDraftIterations_, kDraftGaussianCount_, kDraftShDegree_};
    case domain::splat::OptimizationQuality::kHigh:
      return {kHighIterations_, kHighGaussianCount_, domain::splat::GaussianSet::kMaxShDegree_};
    case domain::splat::OptimizationQuality::kStandard:
      break;
  }
  return {kStandardIterations_, kStandardGaussianCount_, domain::splat::GaussianSet::kMaxShDegree_};
}

int OptimizationQualitySettingsCalculator::CalculateIterations(int preset_iterations,
                                                               std::size_t view_count) {
  if (view_count <= kReferenceViewCount_) {
    return preset_iterations;
  }
  const double iterations = static_cast<double>(preset_iterations) *
                            static_cast<double>(view_count) /
                            static_cast<double>(kReferenceViewCount_);
  return static_cast<int>(
      std::llround(std::min(iterations, static_cast<double>(std::numeric_limits<int>::max()))));
}

}  // namespace phase::core::geometry
