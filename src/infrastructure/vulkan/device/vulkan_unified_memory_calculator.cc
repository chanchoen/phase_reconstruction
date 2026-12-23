#include "infrastructure/vulkan/device/vulkan_unified_memory_calculator.h"

#include <cstdint>

namespace phase::infrastructure::vulkan {

bool VulkanUnifiedMemoryCalculator::Run(const VkPhysicalDeviceMemoryProperties& memory_properties,
                                        VkPhysicalDeviceType device_type) {
  return IsHostMemoryDevice(device_type) || AreAllHeapsDeviceLocal(memory_properties);
}

bool VulkanUnifiedMemoryCalculator::IsHostMemoryDevice(VkPhysicalDeviceType device_type) {
  return device_type == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ||
         device_type == VK_PHYSICAL_DEVICE_TYPE_CPU;
}

bool VulkanUnifiedMemoryCalculator::AreAllHeapsDeviceLocal(
    const VkPhysicalDeviceMemoryProperties& memory_properties) {
  if (memory_properties.memoryHeapCount == 0) {
    return false;
  }
  for (std::uint32_t heap = 0; heap < memory_properties.memoryHeapCount; ++heap) {
    if ((memory_properties.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) == 0) {
      return false;
    }
  }
  return true;
}

}  // namespace phase::infrastructure::vulkan
