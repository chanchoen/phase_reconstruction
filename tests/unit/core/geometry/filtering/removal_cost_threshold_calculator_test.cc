#include "core/geometry/filtering/removal_cost_threshold_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace phase::core::geometry {

TEST(RemovalCostThresholdCalculatorTest, KeepsTheFractionOfTheWholeSetWithTheHighestCosts) {
  const std::vector<float> costs = {5.0f, 1.0f, 8.0f, 3.0f, 2.0f, 7.0f, 4.0f, 6.0f};
  const std::vector<float> views(costs.size(), 1.0f);
  const RemovalCostThreshold result = RemovalCostThresholdCalculator::Run(costs, views, 0.75f);
  EXPECT_EQ(result.pruned_count(), 2u);
  EXPECT_FLOAT_EQ(result.threshold(), 3.0f);
}

TEST(RemovalCostThresholdCalculatorTest, UnobservedGaussiansCountAsKept) {
  const std::vector<float> costs = {0.0f, 0.0f, 9.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
  const std::vector<float> views = {0.0f, 0.0f, 2.0f, 1.0f, 1.0f, 3.0f, 1.0f, 1.0f};
  const RemovalCostThreshold result = RemovalCostThresholdCalculator::Run(costs, views, 0.5f);
  EXPECT_EQ(result.pruned_count(), 4u);
  EXPECT_FLOAT_EQ(result.threshold(), 5.0f);
}

TEST(RemovalCostThresholdCalculatorTest, NeverPrunesMoreThanTheObservedGaussians) {
  const std::vector<float> costs = {0.0f, 0.0f, 0.0f, 2.0f};
  const std::vector<float> views = {0.0f, 0.0f, 0.0f, 1.0f};
  const RemovalCostThreshold result = RemovalCostThresholdCalculator::Run(costs, views, 0.25f);
  EXPECT_EQ(result.pruned_count(), 1u);
  EXPECT_TRUE(std::isinf(result.threshold()) && result.threshold() > 0.0f);
}

TEST(RemovalCostThresholdCalculatorTest, KeepingEverythingPrunesNothing) {
  const std::vector<float> costs = {1.0f, 2.0f, 3.0f};
  const std::vector<float> views = {1.0f, 1.0f, 1.0f};
  const RemovalCostThreshold result = RemovalCostThresholdCalculator::Run(costs, views, 1.0f);
  EXPECT_EQ(result.pruned_count(), 0u);
  EXPECT_LT(result.threshold(), 1.0f);
}

TEST(RemovalCostThresholdCalculatorTest, KeepsNotANumberCostsAndRejectsBadInput) {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const std::vector<float> costs = {nan, 1.0f, 2.0f, 3.0f};
  const std::vector<float> views = {1.0f, 1.0f, 1.0f, 1.0f};
  const RemovalCostThreshold result = RemovalCostThresholdCalculator::Run(costs, views, 0.5f);
  EXPECT_EQ(result.pruned_count(), 2u);
  EXPECT_FLOAT_EQ(result.threshold(), 3.0f);
  EXPECT_THROW(RemovalCostThresholdCalculator::Run(costs, std::vector<float>(3, 1.0f), 0.5f),
               std::invalid_argument);
  EXPECT_THROW(RemovalCostThresholdCalculator::Run(costs, views, 0.0f), std::invalid_argument);
}

}  // namespace phase::core::geometry
