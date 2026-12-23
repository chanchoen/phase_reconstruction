#include "infrastructure/splat/training/splat_contribution_label_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace phase::infrastructure::splat {

TEST(SplatContributionLabelCalculatorTest, SlotsAreTheSortedDistinctLabelsOfEachPixel) {
  Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic> label_image(2, 2);
  label_image << 7u, 3u, 7u, 0u;
  const SplatContributionLabelSlots slots =
      SplatContributionLabelCalculator::CalculateSlots(label_image);
  EXPECT_EQ(slots.labels(), (std::vector<std::uint32_t>{0u, 3u, 7u}));
  ASSERT_EQ(slots.pixel_slots().size(), 4u);
  for (std::size_t pixel = 0; pixel < 4; ++pixel) {
    EXPECT_EQ(slots.labels()[static_cast<std::size_t>(slots.pixel_slots()[pixel])],
              label_image.data()[pixel]);
  }
}

TEST(SplatContributionLabelCalculatorTest, ChunksHoldAtLeastOneAndAtMostAllLabels) {
  EXPECT_EQ(SplatContributionLabelCalculator::CalculateChunkSlotCount(5, 8, 16), 1u);
  EXPECT_EQ(SplatContributionLabelCalculator::CalculateChunkSlotCount(5, 48, 16), 3u);
  EXPECT_EQ(SplatContributionLabelCalculator::CalculateChunkSlotCount(5, 1600, 16), 5u);
}

TEST(SplatContributionLabelCalculatorTest, FixedPointCountersAddToTheirGaussianAndLabel) {
  domain::splat::SplatContributions result;
  result.label_weights().resize(2);
  result.set_total_weight(Eigen::VectorXf::Zero(2));
  const std::vector<std::int32_t> sorted_indices = {1, -1};
  const std::vector<std::uint32_t> labels = {4u, 9u};
  SplatContributionLabelChunk chunk;
  chunk.set_first_slot(1);
  chunk.set_slot_count(1);
  const std::uint32_t half =
      static_cast<std::uint32_t>(SplatContributionLabelCalculator::kWeightScale_ / 2.0);
  const std::vector<std::uint32_t> counters = {half, 0u, half, 0u};
  SplatContributionLabelCalculator::AccumulateWeights(counters, sorted_indices, labels, chunk,
                                                      &result);
  EXPECT_TRUE(result.label_weights()[0].empty());
  ASSERT_EQ(result.label_weights()[1].size(), 1u);
  EXPECT_FLOAT_EQ(result.label_weights()[1].at(9u), 0.5f);
  EXPECT_FLOAT_EQ(result.total_weight()(1), 0.5f);
  EXPECT_FLOAT_EQ(result.total_weight()(0), 0.0f);
}

TEST(SplatContributionLabelCalculatorTest, ZeroCountersAddNoLabel) {
  domain::splat::SplatContributions result;
  result.label_weights().resize(1);
  result.set_total_weight(Eigen::VectorXf::Zero(1));
  SplatContributionLabelChunk chunk;
  chunk.set_slot_count(1);
  SplatContributionLabelCalculator::AccumulateWeights({0u, 0u}, {0}, {3u}, chunk, &result);
  EXPECT_TRUE(result.label_weights()[0].empty());
}

}  // namespace phase::infrastructure::splat
