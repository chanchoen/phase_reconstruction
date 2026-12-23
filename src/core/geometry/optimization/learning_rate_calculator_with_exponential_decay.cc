#include "core/geometry/optimization/learning_rate_calculator_with_exponential_decay.h"

#include <cmath>

namespace phase::core::geometry {

std::optional<float> LearningRateCalculatorWithExponentialDecay::Run(float initial_learning_rate,
                                                                     float final_learning_rate,
                                                                     int iteration,
                                                                     int iteration_count) {
  const bool rates_valid = std::isfinite(initial_learning_rate) &&
                           std::isfinite(final_learning_rate) && initial_learning_rate > 0.0f &&
                           final_learning_rate > 0.0f;
  if (!rates_valid || iteration_count <= 0) {
    return std::nullopt;
  }
  if (iteration <= 0) {
    return initial_learning_rate;
  }
  if (iteration >= iteration_count) {
    return final_learning_rate;
  }
  const double ratio = static_cast<double>(iteration) / static_cast<double>(iteration_count);
  const double log_rate = (1.0 - ratio) * std::log(static_cast<double>(initial_learning_rate)) +
                          ratio * std::log(static_cast<double>(final_learning_rate));
  return static_cast<float>(std::exp(log_rate));
}

}  // namespace phase::core::geometry
