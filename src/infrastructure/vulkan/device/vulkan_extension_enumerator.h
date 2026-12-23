#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_EXTENSION_ENUMERATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_EXTENSION_ENUMERATOR_H_

#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanExtensionEnumerator {
 public:
  static bool IsLayerAvailable(const VulkanDeviceHandles& handles, const char* layer_name);
  static std::vector<std::string> InstanceExtensionNames(const VulkanDeviceHandles& handles,
                                                         const char* layer_name);
  static std::vector<std::string> DriverInstanceExtensionNames(
      PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address);
  static std::vector<std::string> DeviceExtensionNames(const VulkanDeviceHandles& handles,
                                                       VkPhysicalDevice physical_device);

 private:
  static constexpr int kEnumerationAttempts_ = 4;

  static std::vector<std::string> InstanceExtensionNamesFrom(
      PFN_vkEnumerateInstanceExtensionProperties enumerate, const char* layer_name);
  static std::vector<std::string> NamesOf(const std::vector<VkExtensionProperties>& extensions);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_EXTENSION_ENUMERATOR_H_
