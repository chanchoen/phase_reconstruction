#ifndef CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_QUALITY_SETTINGS_CALCULATOR_H_
#define CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_QUALITY_SETTINGS_CALCULATOR_H_

#include <cstddef>

#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

class OptimizationQualitySettingsCalculator {
 public:
  static domain::splat::OptimizationSettings Run(
      domain::splat::OptimizationQuality quality, std::size_t view_count,
      const domain::splat::OptimizationSettings& settings);

  static constexpr std::size_t kReferenceViewCount_ = 250;

 private:
  struct OptimizationQualityPreset {
    int max_iterations = 0;
    int max_gaussian_count = 0;
    int max_sh_degree = 0;
  };

  static OptimizationQualityPreset CalculatePreset(domain::splat::OptimizationQuality quality);
  static int CalculateIterations(int preset_iterations, std::size_t view_count);

  static constexpr int kDraftIterations_ = 3000;
  static constexpr int kDraftGaussianCount_ = 500000;
  static constexpr int kDraftShDegree_ = 2;
  static constexpr int kStandardIterations_ = 5000;
  static constexpr int kStandardGaussianCount_ = 1000000;
  static constexpr int kHighIterations_ = 10000;
  static constexpr int kHighGaussianCount_ = 2000000;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_QUALITY_SETTINGS_CALCULATOR_H_
