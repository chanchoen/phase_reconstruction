#include "infrastructure/vulkan/device/vulkan_queue_family_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <vector>

namespace phase::infrastructure::vulkan {

static VkQueueFamilyProperties FamilyOf(VkQueueFlags flags, std::uint32_t queue_count) {
  VkQueueFamilyProperties family{};
  family.queueFlags = flags;
  family.queueCount = queue_count;
  return family;
}

TEST(VulkanQueueFamilyCalculatorTest, PicksTheFirstFamilyWithGraphicsAndComputeQueues) {
  const std::vector<VkQueueFamilyProperties> families = {
      FamilyOf(VK_QUEUE_TRANSFER_BIT, 2), FamilyOf(VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT, 0),
      FamilyOf(VK_QUEUE_COMPUTE_BIT, 4),
      FamilyOf(VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1),
      FamilyOf(VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT, 8)};
  const std::optional<std::uint32_t> family = VulkanQueueFamilyCalculator::Run(families);
  ASSERT_TRUE(family.has_value());
  EXPECT_EQ(*family, 3u);
}

TEST(VulkanQueueFamilyCalculatorTest, FindsNoFamilyWithoutGraphicsAndCompute) {
  EXPECT_FALSE(VulkanQueueFamilyCalculator::Run({FamilyOf(VK_QUEUE_COMPUTE_BIT, 4)}).has_value());
  EXPECT_FALSE(VulkanQueueFamilyCalculator::Run({}).has_value());
}

TEST(VulkanQueueFamilyCalculatorTest, CapsTheQueueCountAtInteractiveAndBackground) {
  EXPECT_EQ(VulkanQueueFamilyCalculator::QueueCountOf(1), 1u);
  EXPECT_EQ(VulkanQueueFamilyCalculator::QueueCountOf(16),
            VulkanQueueFamilyCalculator::kMaximumQueueCount_);
}

}  // namespace phase::infrastructure::vulkan
