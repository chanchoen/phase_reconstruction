#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/ports/reconstruction/splat_rasterizer_resource_exhausted_error.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanBufferPoolTest, GrowsByAQuarterInSixteenKibibyteSteps) {
  EXPECT_EQ(VulkanBufferPool::GrownCapacity(1, 0), 16384u);
  EXPECT_EQ(VulkanBufferPool::GrownCapacity(16385, 0), 32768u);
  EXPECT_EQ(VulkanBufferPool::GrownCapacity(70000, 65536), 81920u);
  EXPECT_EQ(VulkanBufferPool::GrownCapacity(200000, 65536), 212992u);
}

TEST(VulkanBufferPoolTest, ReusesSlotsAndRetiresTheBuffersItOutgrows) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::vector<VulkanBuffer> retired;
  VulkanBufferPool pool(
      device->allocator(),
      {{VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VulkanMemoryKind::kHostUpload},
       {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VulkanMemoryKind::kDeviceLocal}},
      "test pool", [&retired](VulkanBuffer&& buffer) { retired.push_back(std::move(buffer)); });
  const VkBuffer first = pool.Acquire(0, 100).buffer();
  EXPECT_EQ(pool.Acquire(0, 16384).buffer(), first);
  EXPECT_EQ(pool.allocation_count(), 1u);
  const VkBuffer grown = pool.Acquire(0, 20000).buffer();
  EXPECT_NE(grown, first);
  ASSERT_EQ(retired.size(), 1u);
  EXPECT_EQ(retired[0].buffer(), first);
  pool.Acquire(1, 10);
  EXPECT_EQ(pool.pooled_bytes(), pool.largest_buffer_bytes(0) + pool.largest_buffer_bytes(1));
  pool.ReleaseAll();
  EXPECT_EQ(pool.pooled_bytes(), 0u);
  EXPECT_EQ(retired.size(), 3u);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanBufferPoolTest, ReportsARequestLargerThanTheDeviceBinds) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanBufferPool pool(device->allocator(),
                        {{VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VulkanMemoryKind::kDeviceLocal}},
                        "test pool");
  const std::size_t too_large =
      static_cast<std::size_t>(device->handles().limits().maxStorageBufferRange) + 1;
  try {
    pool.Acquire(0, too_large);
    FAIL() << "expected SplatRasterizerResourceExhaustedError";
  } catch (const core::ports::SplatRasterizerResourceExhaustedError& error) {
    EXPECT_EQ(error.required_bytes(), too_large);
    EXPECT_NE(std::string(error.what()).find("test pool"), std::string::npos);
  }
  EXPECT_THROW(pool.Acquire(1, 1), std::out_of_range);
}

}  // namespace phase::infrastructure::vulkan
