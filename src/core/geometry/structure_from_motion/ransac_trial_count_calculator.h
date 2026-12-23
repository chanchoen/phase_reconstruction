#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RANSAC_TRIAL_COUNT_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RANSAC_TRIAL_COUNT_CALCULATOR_H_

#include <cstddef>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class RansacTrialCountCalculator {
 public:
  static std::size_t Run(double inlier_ratio, Eigen::Index sample_size, std::size_t min_trial_count,
                         std::size_t max_trial_count);

 private:
  static constexpr double kConfidence_ = 0.999;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_RANSAC_TRIAL_COUNT_CALCULATOR_H_
