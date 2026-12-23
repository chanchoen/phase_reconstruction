#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_QUEUE_FAMILY_CALCULATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_QUEUE_FAMILY_CALCULATOR_H_

#include <cstdint>
#include <optional>
#include <vector>

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanQueueFamilyCalculator {
 public:
  static constexpr VkQueueFlags kRequiredQueueFlags_ = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
  static constexpr std::uint32_t kMaximumQueueCount_ = 2;

  static std::optional<std::uint32_t> Run(const std::vector<VkQueueFamilyProperties>& families);
  static std::uint32_t QueueCountOf(std::uint32_t family_queue_count);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_QUEUE_FAMILY_CALCULATOR_H_
