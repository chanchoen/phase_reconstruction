#include "core/geometry/filtering/removal_cost_threshold_calculator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace phase::core::geometry {

RemovalCostThreshold RemovalCostThresholdCalculator::Run(std::span<const float> costs,
                                                         std::span<const float> views,
                                                         float keep_fraction) {
  if (costs.size() != views.size()) {
    throw std::invalid_argument("Removal costs and view counts must have the same length.");
  }
  if (!(keep_fraction > 0.0f && keep_fraction <= 1.0f)) {
    throw std::invalid_argument("The kept fraction must lie in (0, 1].");
  }
  std::vector<float> observed;
  observed.reserve(costs.size());
  for (std::size_t row = 0; row < costs.size(); ++row) {
    if (views[row] > 0.0f) {
      observed.push_back(std::isnan(costs[row]) ? std::numeric_limits<float>::infinity()
                                                : costs[row]);
    }
  }
  const double total = static_cast<double>(costs.size());
  const std::size_t kept =
      static_cast<std::size_t>(std::ceil(static_cast<double>(keep_fraction) * total));
  const std::size_t pruned = std::min(costs.size() - std::min(kept, costs.size()), observed.size());
  RemovalCostThreshold result;
  if (pruned == 0) {
    result.set_threshold(-std::numeric_limits<float>::infinity());
    return result;
  }
  if (pruned == observed.size()) {
    result.set_threshold(std::numeric_limits<float>::infinity());
  } else {
    const std::vector<float>::iterator nth = observed.begin() + static_cast<std::ptrdiff_t>(pruned);
    std::nth_element(observed.begin(), nth, observed.end());
    result.set_threshold(*nth);
  }
  const float threshold = result.threshold();
  result.set_pruned_count(static_cast<std::size_t>(std::count_if(
      observed.begin(), observed.end(), [threshold](float cost) { return cost < threshold; })));
  return result;
}

float RemovalCostThreshold::threshold() const {
  return threshold_;
}

void RemovalCostThreshold::set_threshold(float threshold) {
  threshold_ = threshold;
}

std::size_t RemovalCostThreshold::pruned_count() const {
  return pruned_count_;
}

void RemovalCostThreshold::set_pruned_count(std::size_t pruned_count) {
  pruned_count_ = pruned_count;
}

}  // namespace phase::core::geometry
