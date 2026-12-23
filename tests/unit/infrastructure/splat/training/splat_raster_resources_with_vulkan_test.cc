#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

#include "infrastructure/splat/training/splat_raster_kernels.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

TEST(SplatRasterResourcesWithVulkanTest, ReleasingForgetsTheForwardImageAndCheckpoints) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatRasterResourcesWithVulkan resources(*device);
  const vulkan::VulkanBuffer& image =
      resources.Buffer(SplatRasterResourcesWithVulkan::kImage, 4096);
  EXPECT_GE(image.byte_count(), 4096u);
  EXPECT_EQ(&resources.Buffer(SplatRasterResourcesWithVulkan::kImage, 16), &image);
  resources.set_forward_image(&image);
  resources.set_has_forward_checkpoints(true);
  resources.ReleaseAll();
  EXPECT_EQ(resources.forward_image(), nullptr);
  EXPECT_FALSE(resources.has_forward_checkpoints());
  device->CollectRetired();
}

TEST(SplatRasterResourcesWithVulkanTest, CheckpointBuffersCoverTheBandTiles) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatRasterResourcesWithVulkan resources(*device);
  VulkanSplatDeviceFrame frame;
  frame.set_tile_count_x(4);
  frame.set_band_row_begin(1);
  frame.set_band_row_end(4);
  frame.set_tile_entry_count(64);
  const SplatRasterCheckpointBuffers buffers = resources.AcquireCheckpointBuffers(frame);
  const std::size_t tile_pixels = SplatRasterKernels::kBackwardTilePixels_;
  const std::size_t band_tiles = 12;
  const std::size_t checkpoint_slots = 64 / SplatRasterKernels::kBackwardChunk_ + band_tiles + 1;
  EXPECT_GE(buffers.checkpoints()->byte_count(),
            checkpoint_slots * tile_pixels * 4 * sizeof(float));
  EXPECT_GE(buffers.pixel_finals()->byte_count(), band_tiles * tile_pixels * 4 * sizeof(float));
  EXPECT_GE(buffers.pixel_lasts()->byte_count(), band_tiles * tile_pixels * sizeof(std::int32_t));
  frame.set_tile_entry_count(std::numeric_limits<std::int32_t>::max());
  EXPECT_THROW(resources.AcquireCheckpointBuffers(frame), std::runtime_error);
}

}  // namespace phase::infrastructure::splat
