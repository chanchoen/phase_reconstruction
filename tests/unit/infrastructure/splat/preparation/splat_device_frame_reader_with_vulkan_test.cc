#include "infrastructure/splat/preparation/splat_device_frame_reader_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/preparation/splat_tile_list_calculator.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

TEST(SplatDeviceFrameReaderWithVulkanTest, AnEmptyFrameReadsAsEmptyLists) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  const SplatDeviceFrameReaderWithVulkan reader(*device);
  VulkanSplatDeviceFrame frame;
  frame.set_tile_size(16);
  frame.set_tile_count_x(3);
  frame.set_tile_count_y(2);
  EXPECT_TRUE(reader.ReadInput(resources, frame).sorted_splats.empty());
  const SplatTileLists lists = reader.ReadTileLists(resources, frame);
  EXPECT_EQ(lists.tile_size, 16);
  EXPECT_EQ(lists.tile_count_x, 3);
  EXPECT_EQ(lists.tile_count_y, 2);
  EXPECT_TRUE(lists.tile_offsets.empty());
  EXPECT_TRUE(reader.ReadTileOffsets(resources, frame).empty());
  EXPECT_TRUE(reader.ReadSortedDepths(resources, frame).empty());
}

TEST(SplatDeviceFrameReaderWithVulkanTest, ReadsTheFrameBuffersBack) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  using Resources = SplatPreparationResourcesWithVulkan;
  SplatPreparationResourcesWithVulkan resources(*device);
  const std::vector<float> depths = {1.0f, 2.5f};
  const std::vector<std::int32_t> offsets = {0, 1, 1, 2};
  const std::vector<std::int32_t> tile_splats = {1, 0};
  vulkan::VulkanBuffer& depth_buffer =
      resources.Buffer(Resources::kSortedDepths, 2 * sizeof(float));
  vulkan::VulkanBuffer& offset_buffer =
      resources.Buffer(Resources::kTileOffsets, 4 * sizeof(std::int32_t));
  vulkan::VulkanBuffer& splat_buffer =
      resources.Buffer(Resources::kTileSplats, 2 * sizeof(std::int32_t));
  test_support::WritePreparationValues(*device, resources, depth_buffer, depths);
  test_support::WritePreparationValues(*device, resources, offset_buffer, offsets);
  test_support::WritePreparationValues(*device, resources, splat_buffer, tile_splats);
  VulkanSplatDeviceFrame frame;
  frame.set_splat_count(2);
  frame.set_tile_count_x(3);
  frame.set_tile_count_y(1);
  frame.set_tile_entry_count(2);
  frame.set_sorted_depths(&depth_buffer);
  frame.set_tile_offsets(&offset_buffer);
  frame.set_tile_splats(&splat_buffer);
  const SplatDeviceFrameReaderWithVulkan reader(*device);
  EXPECT_EQ(reader.ReadSortedDepths(resources, frame), depths);
  EXPECT_EQ(reader.ReadTileOffsets(resources, frame), offsets);
  const SplatTileLists lists = reader.ReadTileLists(resources, frame);
  EXPECT_EQ(lists.tile_offsets, offsets);
  EXPECT_EQ(lists.tile_splats, tile_splats);
}

}  // namespace phase::infrastructure::splat
