#ifndef CORE_GEOMETRY_OPTIMIZATION_LEARNING_RATE_CALCULATOR_WITH_EXPONENTIAL_DECAY_H_
#define CORE_GEOMETRY_OPTIMIZATION_LEARNING_RATE_CALCULATOR_WITH_EXPONENTIAL_DECAY_H_

#include <optional>

namespace phase::core::geometry {

class LearningRateCalculatorWithExponentialDecay {
 public:
  static std::optional<float> Run(float initial_learning_rate, float final_learning_rate,
                                  int iteration, int iteration_count);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_LEARNING_RATE_CALCULATOR_WITH_EXPONENTIAL_DECAY_H_
