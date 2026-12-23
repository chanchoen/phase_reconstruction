#include "core/geometry/structure_from_motion/ransac_trial_count_calculator.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

std::size_t RansacTrialCountCalculator::Run(double inlier_ratio, Eigen::Index sample_size,
                                            std::size_t min_trial_count,
                                            std::size_t max_trial_count) {
  const double all_inlier_probability = std::pow(inlier_ratio, static_cast<double>(sample_size));
  if (!(all_inlier_probability > 0.0)) {
    return max_trial_count;
  }
  if (all_inlier_probability >= 1.0) {
    return min_trial_count;
  }
  const double trial_count = std::log(1.0 - kConfidence_) / std::log1p(-all_inlier_probability);
  if (trial_count >= static_cast<double>(max_trial_count)) {
    return max_trial_count;
  }
  return std::max(min_trial_count, static_cast<std::size_t>(std::ceil(trial_count)));
}

}  // namespace phase::core::geometry
