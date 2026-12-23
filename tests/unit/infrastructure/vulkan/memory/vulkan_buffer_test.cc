#include "infrastructure/vulkan/memory/vulkan_buffer.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanBufferTest, HostBuffersRoundTripTheirBytes) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanBuffer buffer(device->allocator(), 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                      VulkanMemoryKind::kHostReadback);
  ASSERT_TRUE(buffer.is_valid());
  EXPECT_TRUE(buffer.is_host_visible());
  EXPECT_EQ(buffer.byte_count(), 64u);
  const std::vector<std::uint32_t> written = {1, 2, 3, 0xdeadbeef};
  buffer.Write(written.data(), written.size() * sizeof(std::uint32_t), 16);
  std::vector<std::uint32_t> read(written.size());
  buffer.Read(read.data(), read.size() * sizeof(std::uint32_t), 16);
  EXPECT_EQ(read, written);
  EXPECT_THROW(buffer.Write(written.data(), 64, 4), std::out_of_range);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanBufferTest, DeviceLocalBuffersRefuseHostAccessAndMoveTheirHandle) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanBuffer buffer(device->allocator(), 0, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                      VulkanMemoryKind::kDeviceLocal);
  EXPECT_GE(buffer.byte_count(), 4u);
  const VkBuffer handle = buffer.buffer();
  VulkanBuffer moved = std::move(buffer);
  EXPECT_FALSE(buffer.is_valid());
  EXPECT_EQ(moved.buffer(), handle);
  std::uint32_t value = 0;
  if (!moved.is_host_visible()) {
    EXPECT_THROW(moved.Write(&value, sizeof(value)), std::logic_error);
  }
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanBufferTest, DeviceLocalBuffersAreMappedOnlyOnUnifiedMemory) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanBuffer buffer(device->allocator(), 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                            VulkanMemoryKind::kDeviceLocal, VulkanMemoryPriority::kResident);
  EXPECT_EQ(buffer.is_host_visible(), device->handles().is_unified_memory());
  if (!buffer.is_host_visible()) {
    EXPECT_FALSE(buffer.is_host_readable());
  }
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan
