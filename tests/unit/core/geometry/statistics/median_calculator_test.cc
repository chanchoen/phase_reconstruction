#include "core/geometry/statistics/median_calculator.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(MedianCalculatorTest, TakesTheMiddleValueOfAnOddCount) {
  EXPECT_FLOAT_EQ(MedianCalculator::Run({5.0f, 1.0f, 3.0f}), 3.0f);
}

TEST(MedianCalculatorTest, TakesTheUpperMiddleValueOfAnEvenCount) {
  EXPECT_FLOAT_EQ(MedianCalculator::Run({4.0f, 1.0f, 3.0f, 2.0f}), 3.0f);
}

TEST(MedianCalculatorTest, NoValuesHaveAMedianOfZero) {
  EXPECT_FLOAT_EQ(MedianCalculator::Run({}), 0.0f);
}

}  // namespace phase::core::geometry
