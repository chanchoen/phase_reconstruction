#include "core/geometry/structure_from_motion/ransac_sample_calculator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <random>

namespace phase::core::geometry {

TEST(RansacSampleCalculatorTest, DrawsDistinctIndicesWithinThePointCount) {
  std::mt19937 generator(7);
  for (int draw = 0; draw < 100; ++draw) {
    std::array<Eigen::Index, 5> sample = RansacSampleCalculator::Run<5>(&generator, 6);
    std::sort(sample.begin(), sample.end());
    EXPECT_EQ(std::adjacent_find(sample.begin(), sample.end()), sample.end());
    EXPECT_GE(sample.front(), 0);
    EXPECT_LT(sample.back(), 6);
  }
}

TEST(RansacSampleCalculatorTest, TheSameSeedDrawsTheSameSample) {
  std::mt19937 first_generator(11);
  std::mt19937 second_generator(11);
  EXPECT_EQ(RansacSampleCalculator::Run<4>(&first_generator, 100),
            RansacSampleCalculator::Run<4>(&second_generator, 100));
}

}  // namespace phase::core::geometry
