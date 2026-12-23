#include "infrastructure/vulkan/device/vulkan_device_handles.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::vulkan {

TEST(VulkanSubgroupLimitsTest, KeepsTheValuesItIsGiven) {
  VulkanSubgroupLimits value;
  value.set_size(7);
  EXPECT_EQ(value.size(), 7u);
  value.set_min_size(7);
  EXPECT_EQ(value.min_size(), 7u);
  value.set_max_size(7);
  EXPECT_EQ(value.max_size(), 7u);
  value.set_size_control_stages(VK_SHADER_STAGE_COMPUTE_BIT);
  EXPECT_EQ(value.size_control_stages(),
            static_cast<VkShaderStageFlags>(VK_SHADER_STAGE_COMPUTE_BIT));
}

TEST(VulkanSubgroupLimitsTest, PinsAComputeSizeInTheRangeOrTakesTheDefaultSize) {
  VulkanSubgroupLimits range;
  range.set_min_size(16);
  range.set_max_size(64);
  range.set_size_control_stages(VK_SHADER_STAGE_COMPUTE_BIT);
  EXPECT_TRUE(range.SetsComputeSize());
  EXPECT_TRUE(range.CanRequireComputeSize(32));
  EXPECT_FALSE(range.CanRequireComputeSize(128));
  range.set_size_control_stages(0);
  EXPECT_FALSE(range.SetsComputeSize());
  EXPECT_FALSE(range.CanRequireComputeSize(32));

  VulkanSubgroupLimits fixed;
  fixed.set_size(32);
  fixed.set_min_size(4);
  fixed.set_max_size(32);
  EXPECT_FALSE(fixed.SetsComputeSize());
  EXPECT_TRUE(fixed.CanRequireComputeSize(32));
  EXPECT_FALSE(fixed.CanRequireComputeSize(16));
}

TEST(VulkanDeviceHandlesTest, KeepsTheValuesItIsGiven) {
  VulkanDeviceHandles value;
  value.set_queue_family_index(7);
  EXPECT_EQ(value.queue_family_index(), 7u);
  value.set_api_version(7);
  EXPECT_EQ(value.api_version(), 7u);
  value.set_has_memory_budget(true);
  EXPECT_EQ(value.has_memory_budget(), true);
  value.set_has_memory_priority(true);
  EXPECT_EQ(value.has_memory_priority(), true);
  value.set_is_unified_memory(true);
  EXPECT_EQ(value.is_unified_memory(), true);
}

}  // namespace phase::infrastructure::vulkan
