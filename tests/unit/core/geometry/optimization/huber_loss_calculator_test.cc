#include "core/geometry/optimization/huber_loss_calculator.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(HuberLossTest, StartsWithoutCostAndWithFullWeight) {
  const HuberLoss loss;
  EXPECT_EQ(loss.cost(), 0.0);
  EXPECT_EQ(loss.weight(), 1.0);
}

TEST(HuberLossCalculatorTest, IsQuadraticInsideTheScale) {
  const HuberLoss loss = HuberLossCalculator::Run(0.25, 1.0);
  EXPECT_EQ(loss.cost(), 0.25);
  EXPECT_EQ(loss.weight(), 1.0);
}

TEST(HuberLossCalculatorTest, IsLinearOutsideTheScale) {
  const HuberLoss loss = HuberLossCalculator::Run(16.0, 1.0);
  EXPECT_DOUBLE_EQ(loss.cost(), 7.0);
  EXPECT_DOUBLE_EQ(loss.weight(), 0.25);
}

TEST(HuberLossCalculatorTest, IsContinuousAtTheScale) {
  EXPECT_NEAR(HuberLossCalculator::Run(0.01 + 1e-12, 0.1).cost(),
              HuberLossCalculator::Run(0.01, 0.1).cost(), 1e-10);
}

}  // namespace phase::core::geometry
