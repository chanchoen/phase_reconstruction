#include "infrastructure/splat/preparation/splat_radix_sorter_with_vulkan.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

TEST(SplatRadixSorterWithVulkanTest, ExclusiveScanSpansSeveralBlockLevels) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const std::size_t count = 3 * SplatPreparationKernels::kBlockSize_ + 17;
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatRadixSorterWithVulkan sorter(*device);
  sorter.ReserveScanLevels(resources, count);
  vulkan::VulkanBuffer& words = resources.Buffer(
      SplatPreparationResourcesWithVulkan::kVisibleOffsets, count * sizeof(std::uint32_t));
  std::vector<std::uint32_t> values(count);
  for (std::size_t index = 0; index < count; ++index) {
    values[index] = static_cast<std::uint32_t>(index % 3);
  }
  test_support::WritePreparationValues(*device, resources, words, values);
  vulkan::VulkanComputeRecording recording(*device, resources.frames(), resources.uploads());
  sorter.RecordExclusiveScan(recording, words, static_cast<std::uint32_t>(count));
  recording.SubmitAndWait();
  const std::vector<std::uint32_t> scanned =
      test_support::ReadPreparationValues<std::uint32_t>(*device, resources, words, count);
  std::uint32_t sum = 0;
  for (std::size_t index = 0; index < count; ++index) {
    ASSERT_EQ(scanned[index], sum) << index;
    sum += values[index];
  }
}

TEST(SplatRadixSorterWithVulkanTest, RadixSortOrdersKeysAndCarriesTheirValues) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::size_t count = 2 * SplatPreparationKernels::kBlockSize_ + 5;
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatRadixSorterWithVulkan sorter(*device);
  sorter.ReserveEntryBuffers(resources, count);
  sorter.ReserveScanLevels(resources,
                           SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(count));
  std::vector<std::uint32_t> keys(count);
  std::vector<std::uint32_t> values(count);
  for (std::size_t index = 0; index < count; ++index) {
    keys[index] = static_cast<std::uint32_t>((index * 2654435761u) % 100003u);
    values[index] = static_cast<std::uint32_t>(index);
  }
  test_support::WritePreparationValues(*device, resources, resources.Buffer(Resources::kKeys0, 0),
                                       keys);
  test_support::WritePreparationValues(*device, resources, resources.Buffer(Resources::kValues0, 0),
                                       values);
  const std::vector<std::uint32_t> device_counts = {static_cast<std::uint32_t>(count),
                                                    static_cast<std::uint32_t>(count), 0u, 0u};
  test_support::WritePreparationValues(
      *device, resources, resources.Buffer(Resources::kDeviceCounts, 0), device_counts);
  vulkan::VulkanComputeRecording recording(*device, resources.frames(), resources.uploads());
  const int result = sorter.RecordRadixSort(recording, static_cast<std::uint32_t>(count) + 100u, 32,
                                            SplatPreparationKernels::kEntryCountSlot_);
  recording.SubmitAndWait();
  const std::vector<std::uint32_t> sorted_keys = test_support::ReadPreparationValues<std::uint32_t>(
      *device, resources, *sorter.entry_buffers().keys()[result], count);
  const std::vector<std::uint32_t> sorted_values =
      test_support::ReadPreparationValues<std::uint32_t>(
          *device, resources, *sorter.entry_buffers().values()[result], count);
  EXPECT_TRUE(std::is_sorted(sorted_keys.begin(), sorted_keys.end()));
  for (std::size_t index = 0; index < count; ++index) {
    ASSERT_EQ(keys[sorted_values[index]], sorted_keys[index]) << index;
    if (index > 0 && sorted_keys[index] == sorted_keys[index - 1]) {
      ASSERT_LT(sorted_values[index - 1], sorted_values[index]) << index;
    }
  }
}

TEST(SplatRadixSorterWithVulkanTest, ForgottenBuffersLeaveNoEntryPointers) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatRadixSorterWithVulkan sorter(*device);
  sorter.ReserveEntryBuffers(resources, 8);
  EXPECT_NE(sorter.entry_buffers().tile_splats(), nullptr);
  sorter.ForgetBuffers();
  EXPECT_EQ(sorter.entry_buffers().keys()[0], nullptr);
  EXPECT_EQ(sorter.entry_buffers().histogram_counts(), nullptr);
}

}  // namespace phase::infrastructure::splat
