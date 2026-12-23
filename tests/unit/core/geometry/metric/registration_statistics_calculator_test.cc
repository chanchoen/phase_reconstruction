#include "core/geometry/metric/registration_statistics_calculator.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(RegistrationStatisticsCalculatorTest, CountsTheUnregisteredImagesAndRoundsTheRatio) {
  const RegistrationStatistics statistics = RegistrationStatisticsCalculator::Run(3, 2);
  EXPECT_EQ(statistics.input_count(), 3u);
  EXPECT_EQ(statistics.registered_count(), 2u);
  EXPECT_EQ(statistics.unregistered_count(), 1u);
  EXPECT_DOUBLE_EQ(statistics.registration_ratio(), 0.667);
  EXPECT_EQ(statistics.unregistered_percent(), 33);
}

TEST(RegistrationStatisticsCalculatorTest, NoInputOrMoreRegisteredThanInputLeavesNothingMissing) {
  const RegistrationStatistics none = RegistrationStatisticsCalculator::Run(0, 0);
  EXPECT_EQ(none.unregistered_count(), 0u);
  EXPECT_DOUBLE_EQ(none.registration_ratio(), 0.0);
  const RegistrationStatistics over = RegistrationStatisticsCalculator::Run(4, 5);
  EXPECT_EQ(over.unregistered_count(), 0u);
  EXPECT_DOUBLE_EQ(over.registration_ratio(), 1.25);
  EXPECT_EQ(over.unregistered_percent(), 0);
}

TEST(RegistrationStatisticsCalculatorTest, ASparseModelCountsItsSkippedImagesAsRegistered) {
  domain::frame::SparseModel model;
  model.images().resize(5);
  model.skipped_images().resize(2);
  const RegistrationStatistics statistics = RegistrationStatisticsCalculator::Run(8, model);
  EXPECT_EQ(statistics.registered_count(), 7u);
  EXPECT_EQ(statistics.unregistered_count(), 1u);
  EXPECT_DOUBLE_EQ(statistics.registration_ratio(), 0.875);
  EXPECT_EQ(statistics.unregistered_percent(), 13);
}

}  // namespace phase::core::geometry
