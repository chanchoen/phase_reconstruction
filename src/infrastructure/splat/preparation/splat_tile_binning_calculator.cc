#include "infrastructure/splat/preparation/splat_tile_binning_calculator.h"

#include <algorithm>

#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"

namespace phase::infrastructure::splat {

int SplatTileBinningCalculator::CalculateTileKeyBits(std::size_t tile_count) {
  int tile_bits = 0;
  while (tile_bits < kMaxTileKeyBits_ && (static_cast<std::size_t>(1) << tile_bits) < tile_count) {
    ++tile_bits;
  }
  return tile_bits;
}

SplatTileBands SplatTileBinningCalculator::CalculateWholeFrameBand(int tile_count_y,
                                                                   std::size_t entry_count) {
  SplatTileBands bands;
  bands.rows().assign(1, {0, tile_count_y});
  bands.entry_counts().assign(1, entry_count);
  return bands;
}

SplatTileBands SplatTileBinningCalculator::CalculateBands(
    const std::vector<std::uint32_t>& row_counts, int tile_count_y, std::size_t entry_budget) {
  SplatTileBands bands;
  int band_begin = 0;
  std::size_t band_entries = 0;
  for (int row = 0; row < tile_count_y; ++row) {
    const std::size_t row_entries = row_counts[static_cast<std::size_t>(row)];
    if (row > band_begin && band_entries + row_entries > entry_budget) {
      bands.rows().push_back({band_begin, row});
      bands.entry_counts().push_back(band_entries);
      band_begin = row;
      band_entries = 0;
    }
    band_entries += row_entries;
  }
  bands.rows().push_back({band_begin, tile_count_y});
  bands.entry_counts().push_back(band_entries);
  return bands;
}

std::size_t SplatTileBinningCalculator::CalculateLargestEntryCount(const SplatTileBands& bands) {
  std::size_t largest_band = 0;
  for (const auto& band_entries : bands.entry_counts()) {
    largest_band = std::max(largest_band, band_entries);
  }
  return largest_band;
}

VulkanTileParameters SplatTileBinningCalculator::CalculateTileParameters(
    const SplatProjectedFrame& frame, std::size_t splat_count, std::size_t entry_count,
    std::pair<int, int> band_rows) {
  return VulkanTileParameters{
      static_cast<std::uint32_t>(splat_count),
      static_cast<std::uint32_t>(entry_count),
      static_cast<std::uint32_t>(frame.tile_count()),
      frame.tile_count_x(),
      frame.tile_size(),
      frame.cull_tiles(),
      frame.min_alpha(),
      band_rows.first,
      band_rows.second,
      SplatPreparationDispatchCalculator::IsSubgroupPerSplat(splat_count) ? 1 : 0};
}

const std::vector<std::pair<int, int>>& SplatTileBands::rows() const {
  return rows_;
}

std::vector<std::pair<int, int>>& SplatTileBands::rows() {
  return rows_;
}

void SplatTileBands::set_rows(const std::vector<std::pair<int, int>>& rows) {
  rows_ = rows;
}

const std::vector<std::size_t>& SplatTileBands::entry_counts() const {
  return entry_counts_;
}

std::vector<std::size_t>& SplatTileBands::entry_counts() {
  return entry_counts_;
}

void SplatTileBands::set_entry_counts(const std::vector<std::size_t>& entry_counts) {
  entry_counts_ = entry_counts;
}

}  // namespace phase::infrastructure::splat
