#include "infrastructure/splat/preparation/splat_tile_binning_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"

namespace phase::infrastructure::splat {

TEST(SplatTileBinningCalculatorTest, TileKeyBitsCoverEveryTileUpToThirtyTwoBits) {
  EXPECT_EQ(SplatTileBinningCalculator::CalculateTileKeyBits(0), 0);
  EXPECT_EQ(SplatTileBinningCalculator::CalculateTileKeyBits(1), 0);
  EXPECT_EQ(SplatTileBinningCalculator::CalculateTileKeyBits(2), 1);
  EXPECT_EQ(SplatTileBinningCalculator::CalculateTileKeyBits(3), 2);
  EXPECT_EQ(SplatTileBinningCalculator::CalculateTileKeyBits(4), 2);
  EXPECT_EQ(SplatTileBinningCalculator::CalculateTileKeyBits(5), 3);
  EXPECT_EQ(SplatTileBinningCalculator::CalculateTileKeyBits(std::size_t{1} << 40),
            SplatTileBinningCalculator::kMaxTileKeyBits_);
}

TEST(SplatTileBinningCalculatorTest, WholeFrameBandSpansEveryRow) {
  const SplatTileBands bands = SplatTileBinningCalculator::CalculateWholeFrameBand(5, 7);
  ASSERT_EQ(bands.rows().size(), 1u);
  EXPECT_EQ(bands.rows()[0], std::make_pair(0, 5));
  EXPECT_EQ(bands.entry_counts(), std::vector<std::size_t>({7}));
}

TEST(SplatTileBinningCalculatorTest, BandsSplitWhereTheBudgetWouldOverflow) {
  const std::vector<std::uint32_t> rows = {3, 3, 3, 3};
  const SplatTileBands pairs = SplatTileBinningCalculator::CalculateBands(rows, 4, 6);
  EXPECT_EQ(pairs.rows(), (std::vector<std::pair<int, int>>{{0, 2}, {2, 4}}));
  EXPECT_EQ(pairs.entry_counts(), std::vector<std::size_t>({6, 6}));
  const SplatTileBands singles = SplatTileBinningCalculator::CalculateBands(rows, 4, 5);
  EXPECT_EQ(singles.rows(), (std::vector<std::pair<int, int>>{{0, 1}, {1, 2}, {2, 3}, {3, 4}}));
}

TEST(SplatTileBinningCalculatorTest, AnOversizedRowKeepsABandOfItsOwn) {
  const SplatTileBands bands =
      SplatTileBinningCalculator::CalculateBands(std::vector<std::uint32_t>{10, 1, 1}, 3, 4);
  EXPECT_EQ(bands.rows(), (std::vector<std::pair<int, int>>{{0, 1}, {1, 3}}));
  EXPECT_EQ(bands.entry_counts(), std::vector<std::size_t>({10, 2}));
  EXPECT_EQ(SplatTileBinningCalculator::CalculateLargestEntryCount(bands), 10u);
}

TEST(SplatTileBinningCalculatorTest, TileParametersCarryTheFrameAndTheBand) {
  SplatProjectedFrame frame;
  frame.set_tile_count(12);
  frame.set_tile_count_x(4);
  frame.set_tile_size(16);
  frame.set_cull_tiles(1);
  frame.set_min_alpha(0.5f);
  const std::size_t many_splats =
      SplatPreparationDispatchCalculator::kSubgroupPerSplatMaxCount_ + 1;
  const VulkanTileParameters parameters =
      SplatTileBinningCalculator::CalculateTileParameters(frame, many_splats, 99, {1, 3});
  EXPECT_EQ(parameters.splat_count, many_splats);
  EXPECT_EQ(parameters.entry_count, 99u);
  EXPECT_EQ(parameters.tile_count, 12u);
  EXPECT_EQ(parameters.tile_count_x, 4);
  EXPECT_EQ(parameters.tile_size, 16);
  EXPECT_EQ(parameters.cull_tiles, 1);
  EXPECT_EQ(parameters.min_alpha, 0.5f);
  EXPECT_EQ(parameters.band_row_begin, 1);
  EXPECT_EQ(parameters.band_row_end, 3);
  EXPECT_EQ(parameters.subgroup_per_splat, 0);
  EXPECT_EQ(
      SplatTileBinningCalculator::CalculateTileParameters(frame, 1, 0, {0, 3}).subgroup_per_splat,
      1);
}

}  // namespace phase::infrastructure::splat
