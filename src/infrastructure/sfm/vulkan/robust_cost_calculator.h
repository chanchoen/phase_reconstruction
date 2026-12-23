#ifndef INFRASTRUCTURE_SFM_VULKAN_ROBUST_COST_CALCULATOR_H_
#define INFRASTRUCTURE_SFM_VULKAN_ROBUST_COST_CALCULATOR_H_

#include <cstddef>
#include <vector>

namespace phase::infrastructure::sfm {

class RobustCostCalculator {
 public:
  static double Run(const std::vector<double>& squared_errors, double huber_scale);

 private:
  static constexpr std::size_t kObservationsPerTask_ = 4096;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_ROBUST_COST_CALCULATOR_H_
