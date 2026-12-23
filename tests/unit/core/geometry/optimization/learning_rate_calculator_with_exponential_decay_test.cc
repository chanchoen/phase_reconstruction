#include "core/geometry/optimization/learning_rate_calculator_with_exponential_decay.h"

#include <gtest/gtest.h>

#include <cmath>

namespace phase::core::geometry {

TEST(LearningRateCalculatorWithExponentialDecay, EndpointsAreExact) {
  EXPECT_EQ(*LearningRateCalculatorWithExponentialDecay::Run(1.6e-4f, 1.6e-6f, 0, 30000), 1.6e-4f);
  EXPECT_EQ(*LearningRateCalculatorWithExponentialDecay::Run(1.6e-4f, 1.6e-6f, 30000, 30000),
            1.6e-6f);
  EXPECT_EQ(*LearningRateCalculatorWithExponentialDecay::Run(1.6e-4f, 1.6e-6f, -5, 30000), 1.6e-4f);
  EXPECT_EQ(*LearningRateCalculatorWithExponentialDecay::Run(1.6e-4f, 1.6e-6f, 40000, 30000),
            1.6e-6f);
}

TEST(LearningRateCalculatorWithExponentialDecay, MidpointIsGeometricMean) {
  const float midpoint =
      *LearningRateCalculatorWithExponentialDecay::Run(1.6e-4f, 1.6e-6f, 500, 1000);
  EXPECT_NEAR(midpoint, 1.6e-5f, 1.6e-5f * 1e-5f);
}

TEST(LearningRateCalculatorWithExponentialDecay, DecaysByConstantFactorPerIteration) {
  const float first = *LearningRateCalculatorWithExponentialDecay::Run(1.0f, 0.01f, 10, 100);
  const float second = *LearningRateCalculatorWithExponentialDecay::Run(1.0f, 0.01f, 11, 100);
  const float third = *LearningRateCalculatorWithExponentialDecay::Run(1.0f, 0.01f, 12, 100);
  EXPECT_NEAR(second / first, std::pow(0.01f, 0.01f), 1e-6f);
  EXPECT_NEAR(third / second, std::pow(0.01f, 0.01f), 1e-6f);
}

TEST(LearningRateCalculatorWithExponentialDecay, RejectsInvalidArguments) {
  EXPECT_FALSE(LearningRateCalculatorWithExponentialDecay::Run(0.0f, 1.0f, 0, 10).has_value());
  EXPECT_FALSE(LearningRateCalculatorWithExponentialDecay::Run(1.0f, -1.0f, 0, 10).has_value());
  EXPECT_FALSE(LearningRateCalculatorWithExponentialDecay::Run(1.0f, 1.0f, 0, 0).has_value());
}

}  // namespace phase::core::geometry
