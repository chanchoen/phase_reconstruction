#include "core/geometry/image/long_side_limit_size_calculator.h"

#include <gtest/gtest.h>

#include <utility>

namespace phase::core::geometry {

TEST(LongSideLimitSizeCalculatorTest, ShrinksTheLongSideAndKeepsTheAspectRatio) {
  EXPECT_EQ(LongSideLimitSizeCalculator::Run(64, 48, 32), (std::pair<int, int>{32, 24}));
  EXPECT_EQ(LongSideLimitSizeCalculator::Run(48, 64, 32), (std::pair<int, int>{24, 32}));
  EXPECT_EQ(LongSideLimitSizeCalculator::Run(1920, 1080, 1000), (std::pair<int, int>{1000, 563}));
}

TEST(LongSideLimitSizeCalculatorTest, NeverEnlargesAndZeroKeepsTheSize) {
  EXPECT_EQ(LongSideLimitSizeCalculator::Run(64, 48, 1000), (std::pair<int, int>{64, 48}));
  EXPECT_EQ(LongSideLimitSizeCalculator::Run(64, 48, 0), (std::pair<int, int>{64, 48}));
}

}  // namespace phase::core::geometry
