#include "infrastructure/sfm/vulkan/robust_cost_calculator.h"

#include <algorithm>

#include "core/geometry/optimization/huber_loss_calculator.h"
#include "wrapped_external/tbb_include.h"

namespace phase::infrastructure::sfm {

double RobustCostCalculator::Run(const std::vector<double>& squared_errors, double huber_scale) {
  const std::size_t observation_count = squared_errors.size();
  const std::size_t task_count =
      (observation_count + kObservationsPerTask_ - 1) / kObservationsPerTask_;
  std::vector<double> partial(task_count, 0.0);
  tbb::parallel_for(
      std::size_t{0}, task_count,
      [&squared_errors, observation_count, huber_scale, &partial](std::size_t task) {
        const std::size_t end = std::min(observation_count, (task + 1) * kObservationsPerTask_);
        double sum = 0.0;
        for (std::size_t observation = task * kObservationsPerTask_; observation < end;
             ++observation) {
          sum += core::geometry::HuberLossCalculator::Run(squared_errors[observation], huber_scale)
                     .cost();
        }
        partial[task] = sum;
      });
  double cost = 0.0;
  for (const auto& value : partial) {
    cost += value;
  }
  return cost;
}

}  // namespace phase::infrastructure::sfm
