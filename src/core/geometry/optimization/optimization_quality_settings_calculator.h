#ifndef CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_QUALITY_SETTINGS_CALCULATOR_H_
#define CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_QUALITY_SETTINGS_CALCULATOR_H_

#include <cstddef>

#include "domain/splat/optimization_settings.h"

namespace phase::core::geometry {

class OptimizationQualitySettingsCalculator {
 public:
  static domain::splat::OptimizationSettings Run(
      domain::splat::OptimizationQuality quality, std::size_t view_count,
      std::size_t iterations_per_view, const domain::splat::OptimizationSettings& settings);

  static constexpr std::size_t kDefaultIterationsPerView_ = 10;

 private:
  struct OptimizationQualityPreset {
    std::size_t min_iterations = 0;
    int max_gaussian_count = 0;
    int max_sh_degree = 0;
  };

  static OptimizationQualityPreset CalculatePreset(domain::splat::OptimizationQuality quality);
  static int CalculateIterations(std::size_t min_iterations, std::size_t view_count,
                                 std::size_t iterations_per_view);

  static constexpr std::size_t kDraftMinIterations_ = 3000;
  static constexpr int kDraftGaussianCount_ = 500000;
  static constexpr int kDraftShDegree_ = 2;
  static constexpr std::size_t kStandardMinIterations_ = 5000;
  static constexpr int kStandardGaussianCount_ = 1000000;
  static constexpr std::size_t kHighMinIterations_ = 10000;
  static constexpr int kHighGaussianCount_ = 2000000;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_OPTIMIZATION_QUALITY_SETTINGS_CALCULATOR_H_
