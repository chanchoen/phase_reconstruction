#include "infrastructure/splat/preparation/splat_tile_list_calculator.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#include "wrapped_external/tbb_include.h"

#include "core/geometry/splatting/gaussian_screen_extent_calculator.h"
#include "infrastructure/splat/preparation/splat_tile_contribution_calculator.h"

namespace phase::infrastructure::splat {

SplatTileLists SplatTileListCalculator::Run(const SplatCompositingInput& input, int image_width,
                                            int image_height) {
  SplatTileLists lists;
  lists.tile_size = core::geometry::GaussianScreenExtentCalculator::kDefaultTileSize_;
  lists.tile_count_x = (image_width + lists.tile_size - 1) / lists.tile_size;
  lists.tile_count_y = (image_height + lists.tile_size - 1) / lists.tile_size;
  const std::size_t tile_count =
      static_cast<std::size_t>(lists.tile_count_x) * static_cast<std::size_t>(lists.tile_count_y);

  std::int64_t entry_count = 0;
  for (const auto& splat : input.sorted_splats) {
    entry_count += static_cast<std::int64_t>(splat.tile_max_x - splat.tile_min_x) *
                   static_cast<std::int64_t>(splat.tile_max_y - splat.tile_min_y);
  }
  if (entry_count > std::numeric_limits<std::int32_t>::max()) {
    throw std::runtime_error(
        "The splats of this render overlap more tiles than 32-bit tile lists can index.");
  }

  std::vector<std::int32_t> counts(tile_count, 0);
  for (const auto& splat : input.sorted_splats) {
    for (int tile_y = splat.tile_min_y; tile_y < splat.tile_max_y; ++tile_y) {
      for (int tile_x = splat.tile_min_x; tile_x < splat.tile_max_x; ++tile_x) {
        ++counts[static_cast<std::size_t>(tile_y) * lists.tile_count_x + tile_x];
      }
    }
  }

  lists.tile_offsets.assign(tile_count + 1, 0);
  std::partial_sum(counts.begin(), counts.end(), lists.tile_offsets.begin() + 1);
  lists.tile_splats.assign(static_cast<std::size_t>(lists.tile_offsets.back()), -1);
  std::vector<std::int32_t> cursor(lists.tile_offsets.begin(), lists.tile_offsets.end() - 1);
  for (std::size_t sorted_index = 0; sorted_index < input.sorted_splats.size(); ++sorted_index) {
    const GpuSplat& splat = input.sorted_splats[sorted_index];
    for (int tile_y = splat.tile_min_y; tile_y < splat.tile_max_y; ++tile_y) {
      for (int tile_x = splat.tile_min_x; tile_x < splat.tile_max_x; ++tile_x) {
        std::int32_t& slot = cursor[static_cast<std::size_t>(tile_y) * lists.tile_count_x + tile_x];
        lists.tile_splats[static_cast<std::size_t>(slot)] = static_cast<std::int32_t>(sorted_index);
        ++slot;
      }
    }
  }
  return lists;
}

SplatTileLists SplatTileListCalculator::Run(const SplatCompositingInput& input, int image_width,
                                            int image_height, float min_alpha) {
  SplatTileLists lists;
  lists.tile_size = core::geometry::GaussianScreenExtentCalculator::kDefaultTileSize_;
  lists.tile_count_x = (image_width + lists.tile_size - 1) / lists.tile_size;
  lists.tile_count_y = (image_height + lists.tile_size - 1) / lists.tile_size;
  const std::size_t tile_count =
      static_cast<std::size_t>(lists.tile_count_x) * static_cast<std::size_t>(lists.tile_count_y);
  const std::size_t splat_count = input.sorted_splats.size();
  const std::size_t block_count = (splat_count + kSplatsPerBlock_ - 1) / kSplatsPerBlock_;
  std::vector<std::vector<std::pair<std::int32_t, std::int32_t>>> blocks(block_count);
  const int tile_size = lists.tile_size;
  const int tile_count_x = lists.tile_count_x;
  tbb::parallel_for(
      tbb::blocked_range<std::size_t>(0, block_count, 1),
      [&input, &blocks, splat_count, tile_size, tile_count_x,
       min_alpha](const tbb::blocked_range<std::size_t>& range) {
        for (std::size_t block = range.begin(); block != range.end(); ++block) {
          std::vector<std::pair<std::int32_t, std::int32_t>>& entries = blocks[block];
          const std::size_t end = std::min(splat_count, (block + 1) * kSplatsPerBlock_);
          for (std::size_t sorted_index = block * kSplatsPerBlock_; sorted_index < end;
               ++sorted_index) {
            const GpuSplat& splat = input.sorted_splats[sorted_index];
            if (!SplatTileContributionCalculator::CanContribute(splat, min_alpha)) {
              continue;
            }
            const float exponent_limit =
                SplatTileContributionCalculator::ExponentLimit(splat, min_alpha);
            for (int tile_y = splat.tile_min_y; tile_y < splat.tile_max_y; ++tile_y) {
              for (int tile_x = splat.tile_min_x; tile_x < splat.tile_max_x; ++tile_x) {
                if (SplatTileContributionCalculator::IsWithinLimit(splat, tile_x, tile_y, tile_size,
                                                                   exponent_limit)) {
                  entries.emplace_back(tile_y * tile_count_x + tile_x,
                                       static_cast<std::int32_t>(sorted_index));
                }
              }
            }
          }
        }
      });
  std::size_t entry_count = 0;
  for (const auto& entries : blocks) {
    entry_count += entries.size();
  }
  if (entry_count > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())) {
    throw std::runtime_error(
        "The splats of this render overlap more tiles than 32-bit tile lists can index.");
  }
  std::vector<std::int32_t> counts(tile_count, 0);
  for (const auto& entries : blocks) {
    for (const auto& entry : entries) {
      ++counts[static_cast<std::size_t>(entry.first)];
    }
  }
  lists.tile_offsets.assign(tile_count + 1, 0);
  std::partial_sum(counts.begin(), counts.end(), lists.tile_offsets.begin() + 1);
  lists.tile_splats.assign(entry_count, -1);
  std::vector<std::int32_t> cursor(lists.tile_offsets.begin(), lists.tile_offsets.end() - 1);
  for (const auto& entries : blocks) {
    for (const auto& [tile, sorted_index] : entries) {
      lists.tile_splats[static_cast<std::size_t>(cursor[static_cast<std::size_t>(tile)]++)] =
          sorted_index;
    }
  }
  return lists;
}

}  // namespace phase::infrastructure::splat
