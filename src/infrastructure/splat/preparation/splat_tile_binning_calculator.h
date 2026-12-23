#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_BINNING_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_BINNING_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/splat/preparation/splat_projected_frame.h"

namespace phase::infrastructure::splat {

class SplatTileBands {
 public:
  const std::vector<std::pair<int, int>>& rows() const;
  std::vector<std::pair<int, int>>& rows();
  void set_rows(const std::vector<std::pair<int, int>>& rows);
  const std::vector<std::size_t>& entry_counts() const;
  std::vector<std::size_t>& entry_counts();
  void set_entry_counts(const std::vector<std::size_t>& entry_counts);

 private:
  std::vector<std::pair<int, int>> rows_;
  std::vector<std::size_t> entry_counts_;
};

class SplatTileBinningCalculator {
 public:
  static constexpr int kMaxTileKeyBits_ = 32;

  static int CalculateTileKeyBits(std::size_t tile_count);
  static SplatTileBands CalculateWholeFrameBand(int tile_count_y, std::size_t entry_count);
  static SplatTileBands CalculateBands(const std::vector<std::uint32_t>& row_counts,
                                       int tile_count_y, std::size_t entry_budget);
  static std::size_t CalculateLargestEntryCount(const SplatTileBands& bands);
  static VulkanTileParameters CalculateTileParameters(const SplatProjectedFrame& frame,
                                                      std::size_t splat_count,
                                                      std::size_t entry_count,
                                                      std::pair<int, int> band_rows);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_BINNING_CALCULATOR_H_
