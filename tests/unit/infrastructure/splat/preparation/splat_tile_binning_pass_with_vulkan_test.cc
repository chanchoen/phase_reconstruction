#include "infrastructure/splat/preparation/splat_tile_binning_pass_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

TEST(SplatTileBinningPassWithVulkanTest, TileEntrySplatsFollowTheSortedPositions) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  using Resources = SplatPreparationResourcesWithVulkan;
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatRadixSorterWithVulkan sorter(*device);
  sorter.ReserveEntryBuffers(resources, 4);
  test_support::WritePreparationValues(*device, resources,
                                       resources.Buffer(Resources::kEntrySlots, 0),
                                       std::vector<std::uint32_t>{10, 11, 12, 13});
  test_support::WritePreparationValues(*device, resources, resources.Buffer(Resources::kValues1, 0),
                                       std::vector<std::uint32_t>{3, 0, 2, 1});
  test_support::WritePreparationValues(*device, resources,
                                       resources.Buffer(Resources::kDeviceCounts, 0),
                                       std::vector<std::uint32_t>{0, 4, 0, 0});
  SplatTileBinningPassWithVulkan binning(*device);
  vulkan::VulkanComputeRecording recording(*device, resources.frames(), resources.uploads());
  VulkanTileParameters parameters{};
  parameters.entry_count = 4;
  binning.RecordTileEntrySplats(recording, sorter.entry_buffers(), 1, parameters);
  recording.SubmitAndWait();
  EXPECT_EQ(test_support::ReadPreparationValues<std::int32_t>(
                *device, resources, *sorter.entry_buffers().tile_splats(), 4),
            (std::vector<std::int32_t>{13, 10, 12, 11}));
}

TEST(SplatTileBinningPassWithVulkanTest, TileOffsetsAreTheFirstEntryOfEachTile) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  using Resources = SplatPreparationResourcesWithVulkan;
  SplatPreparationResourcesWithVulkan resources(*device);
  const std::vector<std::uint32_t> keys = {0, 0, 2, 2, 2, 3};
  SplatRadixSorterWithVulkan sorter(*device);
  sorter.ReserveEntryBuffers(resources, keys.size());
  test_support::WritePreparationValues(*device, resources, resources.Buffer(Resources::kKeys0, 0),
                                       keys);
  test_support::WritePreparationValues(
      *device, resources, resources.Buffer(Resources::kDeviceCounts, 0),
      std::vector<std::uint32_t>{0, static_cast<std::uint32_t>(keys.size()), 0, 0});
  const vulkan::VulkanBuffer& tile_offsets =
      resources.Buffer(Resources::kTileOffsets, 5 * sizeof(std::int32_t));
  VulkanTileParameters parameters{};
  parameters.entry_count = static_cast<std::uint32_t>(keys.size());
  parameters.tile_count = 4;
  SplatTileBinningPassWithVulkan binning(*device);
  vulkan::VulkanComputeRecording recording(*device, resources.frames(), resources.uploads());
  binning.RecordTileOffsets(recording, sorter.entry_buffers(), 0, tile_offsets, parameters, 4);
  recording.SubmitAndWait();
  EXPECT_EQ(test_support::ReadPreparationValues<std::int32_t>(*device, resources, tile_offsets, 5),
            (std::vector<std::int32_t>{0, 2, 2, 5, 6}));
}

TEST(SplatTileBinningPassWithVulkanTest, DeviceEntryCountsLimitTheTileOffsets) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  using Resources = SplatPreparationResourcesWithVulkan;
  SplatPreparationResourcesWithVulkan resources(*device);
  const std::vector<std::uint32_t> keys = {0, 0, 2, 2, 2, 3, 3, 3};
  SplatRadixSorterWithVulkan sorter(*device);
  sorter.ReserveEntryBuffers(resources, keys.size());
  test_support::WritePreparationValues(*device, resources, resources.Buffer(Resources::kKeys0, 0),
                                       keys);
  test_support::WritePreparationValues(*device, resources,
                                       resources.Buffer(Resources::kDeviceCounts, 0),
                                       std::vector<std::uint32_t>{3, 5, 0, 0});
  const vulkan::VulkanBuffer& tile_offsets =
      resources.Buffer(Resources::kTileOffsets, 5 * sizeof(std::int32_t));
  VulkanTileParameters parameters{};
  parameters.entry_count = static_cast<std::uint32_t>(keys.size());
  parameters.tile_count = 4;
  SplatTileBinningPassWithVulkan binning(*device);
  vulkan::VulkanComputeRecording recording(*device, resources.frames(), resources.uploads());
  binning.RecordTileOffsets(recording, sorter.entry_buffers(), 0, tile_offsets, parameters, 4);
  recording.SubmitAndWait();
  EXPECT_EQ(test_support::ReadPreparationValues<std::int32_t>(*device, resources, tile_offsets, 5),
            (std::vector<std::int32_t>{0, 2, 2, 5, 5}));
}

}  // namespace phase::infrastructure::splat
