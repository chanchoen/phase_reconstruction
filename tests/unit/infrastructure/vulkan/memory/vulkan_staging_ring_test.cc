#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>

#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanStagingRingTest, AlignsAllocationsAndReusesChunksOnlyAfterCompletion) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanStagingRing ring(device->allocator(), VulkanMemoryKind::kHostUpload,
                         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 4096);
  const VulkanStagingAllocation first = ring.Allocate(10, 1, 256);
  const VulkanStagingAllocation second = ring.Allocate(10, 1, 256);
  EXPECT_EQ(first.buffer(), second.buffer());
  EXPECT_EQ(first.offset(), 0u);
  EXPECT_EQ(second.offset(), 256u);
  EXPECT_NE(first.data(), nullptr);
  EXPECT_EQ(ring.chunk_count(), 1u);

  const VulkanStagingAllocation large = ring.Allocate(5000, 2);
  EXPECT_EQ(ring.chunk_count(), 2u);
  EXPECT_NE(large.buffer(), first.buffer());

  EXPECT_EQ(ring.Allocate(10, 2).offset(), 512u);
  ring.Reclaim(1);
  EXPECT_EQ(ring.Allocate(10, 3).offset(), 768u);
  ring.Reclaim(3);
  EXPECT_EQ(ring.Allocate(10, 4).offset(), 0u);
  ring.FlushPending();
  EXPECT_THROW(ring.Allocate(10, 4, 3), std::invalid_argument);
  EXPECT_THROW(VulkanStagingRing(device->allocator(), VulkanMemoryKind::kDeviceLocal),
               std::invalid_argument);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanStagingRingTest, ReplacesIdleOversizedChunksInsteadOfKeepingEveryGrownSize) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  static constexpr std::size_t kChunkBytes = 4096;
  VulkanStagingRing ring(device->allocator(), VulkanMemoryKind::kHostUpload,
                         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, kChunkBytes);
  ring.Allocate(10, 1);
  std::uint64_t value = 1;
  for (std::size_t grown = 2 * kChunkBytes; grown <= 16 * kChunkBytes; grown += kChunkBytes) {
    ++value;
    ring.Allocate(grown, value);
    ring.Allocate(grown, value);
    ring.Reclaim(value);
  }

  EXPECT_EQ(ring.chunk_count(), 3u);
  EXPECT_EQ(ring.allocated_bytes(), kChunkBytes + 2 * 16 * kChunkBytes);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanStagingRingTest, KeepsOversizedChunksThatAreInFlightOrStillFit) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  static constexpr std::size_t kChunkBytes = 4096;
  VulkanStagingRing ring(device->allocator(), VulkanMemoryKind::kHostUpload,
                         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, kChunkBytes);
  const VulkanStagingAllocation in_flight = ring.Allocate(2 * kChunkBytes, 1);
  ring.Allocate(3 * kChunkBytes, 1);
  EXPECT_EQ(ring.chunk_count(), 2u);

  ring.Reclaim(1);
  const VulkanStagingAllocation reused = ring.Allocate(2 * kChunkBytes, 2);
  EXPECT_EQ(reused.buffer(), in_flight.buffer());
  ring.Allocate(4 * kChunkBytes, 2);
  EXPECT_EQ(ring.chunk_count(), 2u);
  EXPECT_EQ(ring.allocated_bytes(), 6 * kChunkBytes);
}

TEST(VulkanStagingRingTest, ReleasesChunksThatStayIdleButKeepsTheFirst) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  static constexpr std::size_t kChunkBytes = 4096;
  VulkanStagingRing ring(device->allocator(), VulkanMemoryKind::kHostUpload,
                         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, kChunkBytes);
  ring.Allocate(kChunkBytes, 1);
  ring.Allocate(kChunkBytes, 1);
  ASSERT_EQ(ring.chunk_count(), 2u);
  std::uint64_t value = 1;
  ring.Reclaim(value);
  for (std::size_t reclaim = 0; reclaim < VulkanStagingRing::kIdleReclaimCount_; ++reclaim) {
    ++value;
    ring.Allocate(10, value);
    ring.Reclaim(value);
  }
  EXPECT_EQ(ring.chunk_count(), 1u);
  EXPECT_EQ(ring.allocated_bytes(), kChunkBytes);
}

TEST(VulkanStagingRingTest, StagesStorageDataAtTheDeviceStorageAlignment) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanStagingRing ring(device->allocator(), VulkanMemoryKind::kHostUpload,
                         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 4096);
  const std::array<std::uint32_t, 3> values = {7u, 8u, 9u};
  const std::size_t alignment =
      std::max<std::size_t>(device->allocator().handles().limits().minStorageBufferOffsetAlignment,
                            VulkanStagingRing::kMinStorageAlignment_);

  ring.Allocate(1, 1, 1);
  const VulkanStagingAllocation staged = ring.StageStorage(values.data(), sizeof(values), 1);
  const VulkanStagingAllocation empty = ring.StageStorage(nullptr, 0, 1);

  EXPECT_EQ(staged.offset() % alignment, 0u);
  EXPECT_NE(staged.offset(), 0u);
  EXPECT_EQ(std::memcmp(staged.data(), values.data(), sizeof(values)), 0);
  EXPECT_EQ(empty.offset() % alignment, 0u);
}

}  // namespace phase::infrastructure::vulkan
