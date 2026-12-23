#ifndef CORE_GEOMETRY_FILTERING_REMOVAL_COST_THRESHOLD_CALCULATOR_H_
#define CORE_GEOMETRY_FILTERING_REMOVAL_COST_THRESHOLD_CALCULATOR_H_

#include <cstddef>
#include <span>

namespace phase::core::geometry {

class RemovalCostThreshold {
 public:
  float threshold() const;
  void set_threshold(float threshold);
  std::size_t pruned_count() const;
  void set_pruned_count(std::size_t pruned_count);

 private:
  float threshold_ = 0.0f;
  std::size_t pruned_count_ = 0;
};

class RemovalCostThresholdCalculator {
 public:
  static RemovalCostThreshold Run(std::span<const float> costs, std::span<const float> views,
                                  float keep_fraction);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_FILTERING_REMOVAL_COST_THRESHOLD_CALCULATOR_H_
