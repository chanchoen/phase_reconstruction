#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_UNIFIED_MEMORY_CALCULATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_UNIFIED_MEMORY_CALCULATOR_H_

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanUnifiedMemoryCalculator {
 public:
  static bool Run(const VkPhysicalDeviceMemoryProperties& memory_properties,
                  VkPhysicalDeviceType device_type);

 private:
  static bool IsHostMemoryDevice(VkPhysicalDeviceType device_type);
  static bool AreAllHeapsDeviceLocal(const VkPhysicalDeviceMemoryProperties& memory_properties);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_UNIFIED_MEMORY_CALCULATOR_H_
