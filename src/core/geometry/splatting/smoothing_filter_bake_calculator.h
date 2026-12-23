#ifndef CORE_GEOMETRY_SPLATTING_SMOOTHING_FILTER_BAKE_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_SMOOTHING_FILTER_BAKE_CALCULATOR_H_

#include <span>

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {
class SmoothingFilterBakeCalculator {
 public:
  static void Run(std::span<const float> variances, domain::splat::GaussianSet* gaussians);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_SMOOTHING_FILTER_BAKE_CALCULATOR_H_
