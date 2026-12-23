#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_FUNCTION_LOADER_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_FUNCTION_LOADER_H_

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanFunctionLoader {
 public:
  static void LoadGlobalFunctions(PFN_vkGetInstanceProcAddr get_instance_proc_address,
                                  VulkanGlobalFunctions* functions);
  static const char* LoadInstanceFunctions(VulkanDeviceHandles* handles);
  static const char* LoadDebugUtilsFunctions(VulkanDeviceHandles* handles);
  static const char* LoadDeviceFunctions(VulkanDeviceHandles* handles);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_FUNCTION_LOADER_H_
