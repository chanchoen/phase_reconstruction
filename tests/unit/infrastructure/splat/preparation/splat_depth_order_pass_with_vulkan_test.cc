#include "infrastructure/splat/preparation/splat_depth_order_pass_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

static std::uint32_t DepthKey(float depth) {
  std::uint32_t key = 0;
  std::memcpy(&key, &depth, sizeof(key));
  return key;
}

static vulkan::VulkanBuffer& WriteSlot(vulkan::VulkanDevice& device,
                                       SplatPreparationResourcesWithVulkan& resources,
                                       SplatPreparationResourcesWithVulkan::Slot slot,
                                       const std::vector<std::uint32_t>& words) {
  vulkan::VulkanBuffer& buffer = resources.Buffer(slot, words.size() * sizeof(std::uint32_t));
  test_support::WritePreparationValues(device, resources, buffer, words);
  return buffer;
}

TEST(SplatDepthOrderPassWithVulkanTest, CompactionKeysVisibleSplatsAndGatherFollowsTheOrder) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::vector<float> depths = {5.0f, 1.0f, 2.0f, 9.0f, 4.0f, 3.0f};
  const std::size_t count = depths.size();
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatRadixSorterWithVulkan sorter(*device);
  sorter.ReserveEntryBuffers(resources, count);
  SplatSortBuffers buffers;
  buffers.set_device_counts(sorter.entry_buffers().device_counts());
  test_support::WritePreparationValues(*device, resources,
                                       resources.Buffer(Resources::kDeviceCounts, 0),
                                       std::vector<std::uint32_t>{4, 0, 0, 0});
  buffers.set_tile_counts(
      &WriteSlot(*device, resources, Resources::kTileCounts, {1, 0, 2, 0, 3, 1}));
  buffers.set_visible_offsets(
      &WriteSlot(*device, resources, Resources::kVisibleOffsets, {0, 1, 1, 2, 2, 3}));
  vulkan::VulkanBuffer& depth_buffer = resources.Buffer(Resources::kDepths, count * sizeof(float));
  test_support::WritePreparationValues(*device, resources, depth_buffer, depths);
  buffers.set_depths(&depth_buffer);
  vulkan::VulkanBuffer& compensation_buffer =
      resources.Buffer(Resources::kCompensations, count * sizeof(float));
  test_support::WritePreparationValues(*device, resources, compensation_buffer,
                                       std::vector<float>{0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f});
  buffers.set_compensations(&compensation_buffer);
  std::vector<GpuSplat> projected(count);
  for (std::size_t index = 0; index < count; ++index) {
    projected[index].mean_x = static_cast<float>(index);
  }
  vulkan::VulkanBuffer& projected_buffer =
      resources.Buffer(Resources::kProjected, count * sizeof(GpuSplat));
  test_support::WritePreparationValues(*device, resources, projected_buffer, projected);
  buffers.set_projected(&projected_buffer);
  const std::size_t visible_count = 4;
  buffers.set_sorted_splats(
      &resources.Buffer(Resources::kSortedSplats, visible_count * sizeof(GpuSplat)));
  buffers.set_sorted_depths(
      &resources.Buffer(Resources::kSortedDepths, visible_count * sizeof(float)));
  buffers.set_sorted_indices(
      &resources.Buffer(Resources::kSortedIndices, visible_count * sizeof(std::int32_t)));
  buffers.set_sorted_compensations(
      &resources.Buffer(Resources::kSortedCompensations, visible_count * sizeof(float)));
  buffers.set_entry_offsets(
      &resources.Buffer(Resources::kEntryOffsets, visible_count * sizeof(std::uint32_t)));
  const vulkan::VulkanBuffer& depth_order =
      WriteSlot(*device, resources, Resources::kValues1, {2, 5, 4, 0});

  SplatDepthOrderPassWithVulkan depth_order_pass(*device);
  vulkan::VulkanComputeRecording recording(*device, resources.frames(), resources.uploads());
  depth_order_pass.RecordCompaction(recording, buffers, sorter.entry_buffers(), count);
  depth_order_pass.RecordGather(recording, buffers, depth_order, visible_count);
  recording.SubmitAndWait();

  EXPECT_EQ(
      test_support::ReadPreparationValues<std::uint32_t>(
          *device, resources, *sorter.entry_buffers().keys()[0], visible_count),
      (std::vector<std::uint32_t>{DepthKey(5.0f), DepthKey(2.0f), DepthKey(4.0f), DepthKey(3.0f)}));
  EXPECT_EQ(test_support::ReadPreparationValues<std::uint32_t>(
                *device, resources, *sorter.entry_buffers().values()[0], visible_count),
            (std::vector<std::uint32_t>{0, 2, 4, 5}));
  EXPECT_EQ(test_support::ReadPreparationValues<float>(*device, resources, *buffers.sorted_depths(),
                                                       visible_count),
            (std::vector<float>{2.0f, 3.0f, 4.0f, 5.0f}));
  EXPECT_EQ(test_support::ReadPreparationValues<std::int32_t>(
                *device, resources, *buffers.sorted_indices(), visible_count),
            (std::vector<std::int32_t>{2, 5, 4, 0}));
  EXPECT_EQ(test_support::ReadPreparationValues<std::uint32_t>(
                *device, resources, *buffers.entry_offsets(), visible_count),
            (std::vector<std::uint32_t>{2, 1, 3, 1}));
  EXPECT_EQ(test_support::ReadPreparationValues<float>(
                *device, resources, *buffers.sorted_compensations(), visible_count),
            (std::vector<float>{0.7f, 1.0f, 0.9f, 0.5f}));
  const std::vector<GpuSplat> sorted_splats = test_support::ReadPreparationValues<GpuSplat>(
      *device, resources, *buffers.sorted_splats(), visible_count);
  EXPECT_EQ(sorted_splats[1].mean_x, 5.0f);
}

}  // namespace phase::infrastructure::splat
