#include "core/geometry/sampling/unit_interval_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace phase::core::geometry {

TEST(UnitIntervalCalculatorTest, MapsTheHighTwentyFourBitsOntoTheHalfOpenUnitInterval) {
  EXPECT_EQ(UnitIntervalCalculator::Run(0u), 0.0f);
  EXPECT_EQ(UnitIntervalCalculator::Run(0xFFu), 0.0f);
  EXPECT_EQ(UnitIntervalCalculator::Run(0x80000000u), 0.5f);
  const float largest = UnitIntervalCalculator::Run(std::numeric_limits<std::uint32_t>::max());
  EXPECT_LT(largest, 1.0f);
  EXPECT_EQ(largest, 1.0f - 1.0f / 16777216.0f);
}

}  // namespace phase::core::geometry
