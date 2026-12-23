#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_CREATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_CREATOR_H_

#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/device/vulkan_instance_extension_calculator.h"

namespace phase::infrastructure::vulkan {

class VulkanInstanceLayerSettings;
class VulkanValidationLog;

class VulkanInstanceCreator {
 public:
  static constexpr const char* kApplicationName_ = "PhaseTransition";

  static VkResult Run(const VulkanInstanceExtensionSelection& selection,
                      PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address,
                      bool uses_metal_argument_buffers, VulkanValidationLog* validation_log,
                      VulkanDeviceHandles* handles);
  static void CreateMessenger(VulkanValidationLog* validation_log, VulkanDeviceHandles* handles);

 private:
  static VkDebugUtilsMessengerCreateInfoEXT MessengerInfo(VulkanValidationLog* validation_log);
  static VkLayerSettingsCreateInfoEXT LayerSettingsInfo(
      const VulkanInstanceLayerSettings& layer_settings);
  static VkDirectDriverLoadingInfoLUNARG DirectDriverInfo(
      PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address);
  static VkDirectDriverLoadingListLUNARG DirectDriverList(
      const VkDirectDriverLoadingInfoLUNARG& driver_info);
  static VkApplicationInfo ApplicationInfo();
  static std::vector<const char*> NamesOf(const std::vector<std::string>& names);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_CREATOR_H_
