#include "infrastructure/vulkan/device/vulkan_queue_family_calculator.h"

#include <algorithm>

namespace phase::infrastructure::vulkan {

std::optional<std::uint32_t> VulkanQueueFamilyCalculator::Run(
    const std::vector<VkQueueFamilyProperties>& families) {
  for (std::uint32_t family = 0; family < families.size(); ++family) {
    if ((families[family].queueFlags & kRequiredQueueFlags_) == kRequiredQueueFlags_ &&
        families[family].queueCount > 0) {
      return family;
    }
  }
  return std::nullopt;
}

std::uint32_t VulkanQueueFamilyCalculator::QueueCountOf(std::uint32_t family_queue_count) {
  return std::min<std::uint32_t>(family_queue_count, kMaximumQueueCount_);
}

}  // namespace phase::infrastructure::vulkan
