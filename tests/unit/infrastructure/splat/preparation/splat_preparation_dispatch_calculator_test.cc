#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"

namespace phase::infrastructure::splat {

TEST(SplatPreparationDispatchCalculatorTest, BlockCountRoundsUp) {
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateBlockCount(0, 256), 0u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateBlockCount(1, 256), 1u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateBlockCount(256, 256), 1u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateBlockCount(257, 256), 2u);
}

TEST(SplatPreparationDispatchCalculatorTest, ThreadAndBlockGroupsDispatchAtLeastOneGroup) {
  const std::size_t threadgroup = SplatPreparationKernels::kThreadgroupSize_;
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateThreadGroups(0), 1u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateThreadGroups(threadgroup), 1u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateThreadGroups(threadgroup + 1), 2u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateBlockGroups(0), 1u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateBlockGroups(5), 5u);
}

TEST(SplatPreparationDispatchCalculatorTest, SubgroupWorkgroupsHoldOneItemPerSubgroup) {
  const std::size_t threadgroup = SplatPreparationKernels::kThreadgroupSize_;
  const std::size_t per_group = threadgroup / 32;
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateSubgroupWorkgroupCount(0, 32), 1u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateSubgroupWorkgroupCount(per_group, 32), 1u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateSubgroupWorkgroupCount(per_group + 1, 32),
            2u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateSubgroupWorkgroupCount(threadgroup + 1, 0),
            2u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateSubgroupWorkgroupCount(3, 4 * threadgroup),
            3u);
}

TEST(SplatPreparationDispatchCalculatorTest, ProjectionLeavesSubgroupsAboveTheGaussianLimit) {
  const std::size_t limit = SplatPreparationDispatchCalculator::kSubgroupPerGaussianMaxCount_;
  const std::size_t threadgroup = SplatPreparationKernels::kThreadgroupSize_;
  EXPECT_TRUE(SplatPreparationDispatchCalculator::IsSubgroupPerGaussian(limit));
  EXPECT_FALSE(SplatPreparationDispatchCalculator::IsSubgroupPerGaussian(limit + 1));
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateProjectionGroupCount(limit, 32),
            limit / (threadgroup / 32));
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateProjectionGroupCount(limit + 1, 32),
            (limit + threadgroup) / threadgroup);
}

TEST(SplatPreparationDispatchCalculatorTest, TileEntriesLeaveSubgroupsAboveTheSplatLimit) {
  const std::size_t limit = SplatPreparationDispatchCalculator::kSubgroupPerSplatMaxCount_;
  const std::size_t threadgroup = SplatPreparationKernels::kThreadgroupSize_;
  EXPECT_TRUE(SplatPreparationDispatchCalculator::IsSubgroupPerSplat(limit));
  EXPECT_FALSE(SplatPreparationDispatchCalculator::IsSubgroupPerSplat(limit + 1));
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateEntryGroups(limit, 32),
            limit / (threadgroup / 32));
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateEntryGroups(limit + 1, 32),
            (limit + threadgroup) / threadgroup);
}

TEST(SplatPreparationDispatchCalculatorTest, RadixHistogramHasOneBinRowPerBlock) {
  const std::size_t block = SplatPreparationKernels::kBlockSize_;
  const std::size_t bins = SplatPreparationKernels::kRadixBinCount_;
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(0), 0u);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(1), bins);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(block), bins);
  EXPECT_EQ(SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(block + 1), 2 * bins);
}

}  // namespace phase::infrastructure::splat
