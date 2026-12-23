#include "infrastructure/vulkan/device/vulkan_unified_memory_calculator.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::vulkan {

struct UnifiedMemoryHeaps {
  static VkPhysicalDeviceMemoryProperties DeviceAndHostHeaps() {
    VkPhysicalDeviceMemoryProperties properties = DeviceOnlyHeaps();
    properties.memoryHeaps[1].flags = 0;
    return properties;
  }

  static VkPhysicalDeviceMemoryProperties DeviceOnlyHeaps() {
    VkPhysicalDeviceMemoryProperties properties{};
    properties.memoryHeapCount = 2;
    properties.memoryHeaps[0].flags = VK_MEMORY_HEAP_DEVICE_LOCAL_BIT;
    properties.memoryHeaps[1].flags = VK_MEMORY_HEAP_DEVICE_LOCAL_BIT;
    return properties;
  }
};

TEST(VulkanUnifiedMemoryCalculatorTest, ADiscreteGpuWithAHostHeapIsNotUnified) {
  EXPECT_FALSE(VulkanUnifiedMemoryCalculator::Run(UnifiedMemoryHeaps::DeviceAndHostHeaps(),
                                                  VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU));
}

TEST(VulkanUnifiedMemoryCalculatorTest, AnIntegratedGpuIsUnifiedWhateverItsHeaps) {
  EXPECT_TRUE(VulkanUnifiedMemoryCalculator::Run(UnifiedMemoryHeaps::DeviceAndHostHeaps(),
                                                 VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU));
  EXPECT_TRUE(VulkanUnifiedMemoryCalculator::Run(UnifiedMemoryHeaps::DeviceAndHostHeaps(),
                                                 VK_PHYSICAL_DEVICE_TYPE_CPU));
}

TEST(VulkanUnifiedMemoryCalculatorTest, OnlyDeviceLocalHeapsMeanUnifiedMemory) {
  EXPECT_TRUE(VulkanUnifiedMemoryCalculator::Run(UnifiedMemoryHeaps::DeviceOnlyHeaps(),
                                                 VK_PHYSICAL_DEVICE_TYPE_OTHER));
  EXPECT_FALSE(VulkanUnifiedMemoryCalculator::Run(VkPhysicalDeviceMemoryProperties{},
                                                  VK_PHYSICAL_DEVICE_TYPE_OTHER));
}

}  // namespace phase::infrastructure::vulkan
