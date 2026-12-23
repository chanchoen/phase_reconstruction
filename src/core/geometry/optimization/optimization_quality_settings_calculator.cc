#include "core/geometry/optimization/optimization_quality_settings_calculator.h"

namespace phase::core::geometry {

domain::splat::OptimizationSettings OptimizationQualitySettingsCalculator::Run(
    domain::splat::OptimizationQuality quality,
    const domain::splat::OptimizationSettings& settings) {
  const OptimizationQualityPreset preset = CalculatePreset(quality);
  domain::splat::OptimizationSettings quality_settings = settings;
  quality_settings.set_max_iterations(preset.max_iterations);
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

}  // namespace phase::core::geometry
