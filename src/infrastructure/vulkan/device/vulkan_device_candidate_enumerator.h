#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CANDIDATE_ENUMERATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CANDIDATE_ENUMERATOR_H_

#include <cstdint>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_baseline_checker.h"
#include "infrastructure/vulkan/device/vulkan_device_context.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanDeviceCandidate {
 public:
  VkPhysicalDevice physical_device() const;
  void set_physical_device(VkPhysicalDevice physical_device);
  const VulkanDeviceDescription& description() const;
  VulkanDeviceDescription& description();
  void set_description(const VulkanDeviceDescription& description);
  const VulkanDeviceCapabilities& capabilities() const;
  VulkanDeviceCapabilities& capabilities();
  void set_capabilities(const VulkanDeviceCapabilities& capabilities);
  VkDriverId driver_id() const;
  void set_driver_id(VkDriverId driver_id);
  std::uint32_t queue_family_index() const;
  void set_queue_family_index(std::uint32_t queue_family_index);
  std::uint32_t queue_count() const;
  void set_queue_count(std::uint32_t queue_count);

 private:
  VkPhysicalDevice physical_device_ = VK_NULL_HANDLE;
  VulkanDeviceDescription description_;
  VulkanDeviceCapabilities capabilities_;
  VkDriverId driver_id_ = static_cast<VkDriverId>(0);
  std::uint32_t queue_family_index_ = 0;
  std::uint32_t queue_count_ = 0;
};

class VulkanDeviceCandidateEnumerator {
 public:
  static std::vector<VulkanDeviceCandidate> Run(const VulkanDeviceHandles& handles);

 private:
  static std::vector<VkPhysicalDevice> PhysicalDevices(const VulkanDeviceHandles& handles);
  static VulkanDeviceCandidate ReadCandidate(const VulkanDeviceHandles& handles,
                                             VkPhysicalDevice physical_device);
  static void ReadProperties(const VulkanDeviceHandles& handles, VulkanDeviceCandidate* candidate);
  static void ReadIdentifiersAndSubgroup(const VulkanDeviceHandles& handles,
                                         VulkanDeviceCandidate* candidate);
  static void ReadFeatures(const VulkanDeviceHandles& handles, VulkanDeviceCandidate* candidate);
  static void ChainMemoryPriorityFeatures(
      const VulkanDeviceCapabilities& capabilities, VkPhysicalDeviceFeatures2* features,
      VkPhysicalDeviceMemoryPriorityFeaturesEXT* memory_priority,
      VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT* pageable);
  static void ReadQueueFamily(const VulkanDeviceHandles& handles, VulkanDeviceCandidate* candidate);
  static VulkanDeviceType TypeOf(VkPhysicalDeviceType type);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CANDIDATE_ENUMERATOR_H_
