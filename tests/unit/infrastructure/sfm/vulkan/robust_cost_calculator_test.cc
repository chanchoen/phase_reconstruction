#include "infrastructure/sfm/vulkan/robust_cost_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include "core/geometry/optimization/huber_loss_calculator.h"

namespace phase::infrastructure::sfm {

TEST(RobustCostCalculatorTest, SumsTheHuberCostOfEverySquaredError) {
  const std::vector<double> squared_errors = {0.25, 4.0, 100.0};
  double expected = 0.0;
  for (const double squared_error : squared_errors) {
    expected += core::geometry::HuberLossCalculator::Run(squared_error, 1.0).cost();
  }
  EXPECT_DOUBLE_EQ(RobustCostCalculator::Run(squared_errors, 1.0), expected);
}

TEST(RobustCostCalculatorTest, AddsUpMoreErrorsThanOneTaskHolds) {
  const std::vector<double> squared_errors(10000, 0.5);
  const double single = core::geometry::HuberLossCalculator::Run(0.5, 2.0).cost();
  EXPECT_NEAR(RobustCostCalculator::Run(squared_errors, 2.0),
              single * static_cast<double>(squared_errors.size()), 1e-9);
}

TEST(RobustCostCalculatorTest, HasNoCostWithoutErrors) {
  EXPECT_EQ(RobustCostCalculator::Run({}, 1.0), 0.0);
}

}  // namespace phase::infrastructure::sfm
