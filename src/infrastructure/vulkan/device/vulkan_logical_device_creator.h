#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_LOGICAL_DEVICE_CREATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_LOGICAL_DEVICE_CREATOR_H_

#include <cstdint>
#include <string>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_device_candidate_enumerator.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanLogicalDeviceCreator {
 public:
  static constexpr float kInteractiveQueuePriority_ = 1.0f;
  static constexpr float kBackgroundQueuePriority_ = 0.5f;

  static void Run(const VulkanDeviceCandidate& candidate,
                  const std::vector<std::string>& extensions, VulkanDeviceHandles* handles);

 private:
  static void CreateDevice(const VulkanDeviceCandidate& candidate,
                           const std::vector<std::string>& extensions, std::uint32_t queue_count,
                           VulkanDeviceHandles* handles);
  static void LoadDeviceFunctions(const VulkanDeviceCandidate& candidate,
                                  VulkanDeviceHandles* handles);
  static void RetrieveQueues(const VulkanDeviceCandidate& candidate, std::uint32_t queue_count,
                             VulkanDeviceHandles* handles);
  static void ReadDeviceLimits(const VulkanDeviceCandidate& candidate,
                               const std::vector<std::string>& extensions,
                               VulkanDeviceHandles* handles);
  static bool HasExtension(const std::vector<std::string>& extensions, const char* name);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_LOGICAL_DEVICE_CREATOR_H_
