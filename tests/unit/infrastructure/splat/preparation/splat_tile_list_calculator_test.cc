#include "infrastructure/splat/preparation/splat_tile_list_calculator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/splat/preparation/splat_tile_contribution_calculator.h"

namespace phase::infrastructure::splat {

static GpuSplat MakeTileRectangle(int tile_min_x, int tile_min_y, int tile_max_x, int tile_max_y) {
  GpuSplat splat{};
  splat.tile_min_x = tile_min_x;
  splat.tile_min_y = tile_min_y;
  splat.tile_max_x = tile_max_x;
  splat.tile_max_y = tile_max_y;
  return splat;
}

TEST(SplatTileListCalculator, BinsSplatsInCompositingOrder) {
  SplatCompositingInput input;
  input.sorted_splats = {MakeTileRectangle(0, 0, 2, 1), MakeTileRectangle(1, 0, 3, 2),
                         MakeTileRectangle(2, 1, 3, 2)};
  const SplatTileLists lists = SplatTileListCalculator::Run(input, 40, 20);
  EXPECT_EQ(lists.tile_size, 16);
  EXPECT_EQ(lists.tile_count_x, 3);
  EXPECT_EQ(lists.tile_count_y, 2);
  EXPECT_EQ(lists.tile_offsets, (std::vector<std::int32_t>{0, 1, 3, 4, 4, 5, 7}));
  EXPECT_EQ(lists.tile_splats, (std::vector<std::int32_t>{0, 0, 1, 1, 1, 1, 2}));
}

TEST(SplatTileListCalculator, EmptyInputGivesEmptyLists) {
  const SplatTileLists lists = SplatTileListCalculator::Run(SplatCompositingInput{}, 17, 16);
  EXPECT_EQ(lists.tile_count_x, 2);
  EXPECT_EQ(lists.tile_count_y, 1);
  EXPECT_EQ(lists.tile_offsets, (std::vector<std::int32_t>{0, 0, 0}));
  EXPECT_TRUE(lists.tile_splats.empty());
}

TEST(SplatTileListCalculator, RejectsMoreEntriesThan32BitOffsetsHold) {
  SplatCompositingInput input;
  input.sorted_splats = {MakeTileRectangle(0, 0, 70000, 70000)};
  EXPECT_THROW(SplatTileListCalculator::Run(input, 32, 32), std::runtime_error);

  input.sorted_splats = {MakeTileRectangle(0, 0, 32768, 32768),
                         MakeTileRectangle(0, 0, 32768, 32768)};
  EXPECT_THROW(SplatTileListCalculator::Run(input, 32, 32), std::runtime_error);
}

static GpuSplat MakeGaussian(float mean_x, float mean_y, float sigma_x, float sigma_y,
                             float opacity, int image_width, int image_height) {
  GpuSplat splat{};
  splat.mean_x = mean_x;
  splat.mean_y = mean_y;
  splat.conic_a = 1.0f / (sigma_x * sigma_x);
  splat.conic_c = 1.0f / (sigma_y * sigma_y);
  splat.opacity = opacity;
  const float radius = 3.0f * std::max(sigma_x, sigma_y);
  splat.pixel_min_x = std::max(0, static_cast<int>(std::floor(mean_x - radius)));
  splat.pixel_min_y = std::max(0, static_cast<int>(std::floor(mean_y - radius)));
  splat.pixel_max_x = std::min(image_width, static_cast<int>(std::ceil(mean_x + radius)));
  splat.pixel_max_y = std::min(image_height, static_cast<int>(std::ceil(mean_y + radius)));
  splat.tile_min_x = splat.pixel_min_x / 16;
  splat.tile_min_y = splat.pixel_min_y / 16;
  splat.tile_max_x = (splat.pixel_max_x + 15) / 16;
  splat.tile_max_y = (splat.pixel_max_y + 15) / 16;
  return splat;
}

TEST(SplatTileListCalculator, CullingDropsOnlyTilesNoPixelOfWhichReachesMinAlpha) {
  const int width = 320;
  const int height = 240;
  const float min_alpha = 1.0f / 255.0f;
  SplatCompositingInput input;
  input.sorted_splats = {
      MakeGaussian(160.0f, 120.0f, 40.0f, 3.0f, 0.9f, width, height),
      MakeGaussian(60.0f, 60.0f, 20.0f, 20.0f, 0.02f, width, height),
      MakeGaussian(250.0f, 180.0f, 6.0f, 6.0f, 0.001f, width, height),
  };
  const SplatTileLists full = SplatTileListCalculator::Run(input, width, height);
  const SplatTileLists culled = SplatTileListCalculator::Run(input, width, height, min_alpha);
  EXPECT_LT(culled.tile_splats.size(), full.tile_splats.size() / 2) << full.tile_splats.size();
  ASSERT_EQ(culled.tile_offsets.size(), full.tile_offsets.size());
  for (std::size_t tile = 0; tile + 1 < full.tile_offsets.size(); ++tile) {
    const std::vector<std::int32_t> full_tile(
        full.tile_splats.begin() + full.tile_offsets[tile],
        full.tile_splats.begin() + full.tile_offsets[tile + 1]);
    const std::vector<std::int32_t> culled_tile(
        culled.tile_splats.begin() + culled.tile_offsets[tile],
        culled.tile_splats.begin() + culled.tile_offsets[tile + 1]);
    EXPECT_TRUE(
        std::includes(full_tile.begin(), full_tile.end(), culled_tile.begin(), culled_tile.end()))
        << tile;
    const int tile_x = static_cast<int>(tile) % full.tile_count_x;
    const int tile_y = static_cast<int>(tile) / full.tile_count_x;
    for (const std::int32_t index : full_tile) {
      if (std::find(culled_tile.begin(), culled_tile.end(), index) != culled_tile.end()) {
        continue;
      }
      const GpuSplat& splat = input.sorted_splats[static_cast<std::size_t>(index)];
      for (int y = std::max(tile_y * 16, splat.pixel_min_y);
           y < std::min((tile_y + 1) * 16, splat.pixel_max_y); ++y) {
        for (int x = std::max(tile_x * 16, splat.pixel_min_x);
             x < std::min((tile_x + 1) * 16, splat.pixel_max_x); ++x) {
          const float dx = static_cast<float>(x) + 0.5f - splat.mean_x;
          const float dy = static_cast<float>(y) + 0.5f - splat.mean_y;
          const float alpha =
              splat.opacity * std::exp(-0.5f * (splat.conic_a * dx * dx + splat.conic_c * dy * dy));
          EXPECT_LT(alpha, min_alpha) << "splat " << index << " pixel " << x << "," << y;
        }
      }
    }
  }
  EXPECT_EQ(std::count(culled.tile_splats.begin(), culled.tile_splats.end(), 2), 0);
  EXPECT_FALSE(SplatTileContributionCalculator::CanContribute(input.sorted_splats[2], min_alpha));
}

}  // namespace phase::infrastructure::splat
