#include "core/geometry/structure_from_motion/ransac_trial_count_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>

namespace phase::core::geometry {

TEST(RansacTrialCountCalculatorTest, NeedsFewerTrialsWithMoreInliers) {
  const std::size_t half = RansacTrialCountCalculator::Run(0.5, 7, 1, 100000);
  const std::size_t most = RansacTrialCountCalculator::Run(0.9, 7, 1, 100000);
  EXPECT_EQ(half, 881u);
  EXPECT_LT(most, half);
}

TEST(RansacTrialCountCalculatorTest, StaysWithinTheGivenLimits) {
  EXPECT_EQ(RansacTrialCountCalculator::Run(0.0, 5, 32, 1000), 1000u);
  EXPECT_EQ(RansacTrialCountCalculator::Run(1.0, 5, 32, 1000), 32u);
  EXPECT_EQ(RansacTrialCountCalculator::Run(0.99, 5, 32, 1000), 32u);
  EXPECT_EQ(RansacTrialCountCalculator::Run(0.05, 5, 32, 1000), 1000u);
}

}  // namespace phase::core::geometry
