#include "infrastructure/vulkan/device/vulkan_function_loader.h"

namespace phase::infrastructure::vulkan {

void VulkanFunctionLoader::LoadGlobalFunctions(PFN_vkGetInstanceProcAddr get_instance_proc_address,
                                               VulkanGlobalFunctions* functions) {
  functions->vkGetInstanceProcAddr = get_instance_proc_address;
#define PHASE_VULKAN_LOAD_GLOBAL_FUNCTION(name) \
  functions->name =                             \
      reinterpret_cast<PFN_##name>(functions->vkGetInstanceProcAddr(VK_NULL_HANDLE, #name));
  PHASE_VULKAN_GLOBAL_FUNCTIONS(PHASE_VULKAN_LOAD_GLOBAL_FUNCTION)
#undef PHASE_VULKAN_LOAD_GLOBAL_FUNCTION
}

const char* VulkanFunctionLoader::LoadInstanceFunctions(VulkanDeviceHandles* handles) {
  const char* missing_function = nullptr;
#define PHASE_VULKAN_LOAD_INSTANCE_FUNCTION(name)                                     \
  handles->instance_functions().name = reinterpret_cast<PFN_##name>(                  \
      handles->global_functions().vkGetInstanceProcAddr(handles->instance(), #name)); \
  if (handles->instance_functions().name == nullptr && missing_function == nullptr) { \
    missing_function = #name;                                                         \
  }
  PHASE_VULKAN_INSTANCE_FUNCTIONS(PHASE_VULKAN_LOAD_INSTANCE_FUNCTION)
#undef PHASE_VULKAN_LOAD_INSTANCE_FUNCTION
  return missing_function;
}

const char* VulkanFunctionLoader::LoadDebugUtilsFunctions(VulkanDeviceHandles* handles) {
  const char* missing_function = nullptr;
#define PHASE_VULKAN_LOAD_DEBUG_UTILS_FUNCTION(name)                                     \
  handles->debug_utils_functions().name = reinterpret_cast<PFN_##name>(                  \
      handles->global_functions().vkGetInstanceProcAddr(handles->instance(), #name));    \
  if (handles->debug_utils_functions().name == nullptr && missing_function == nullptr) { \
    missing_function = #name;                                                            \
  }
  PHASE_VULKAN_DEBUG_UTILS_FUNCTIONS(PHASE_VULKAN_LOAD_DEBUG_UTILS_FUNCTION)
#undef PHASE_VULKAN_LOAD_DEBUG_UTILS_FUNCTION
  return missing_function;
}

const char* VulkanFunctionLoader::LoadDeviceFunctions(VulkanDeviceHandles* handles) {
  const char* missing_function = nullptr;
#define PHASE_VULKAN_LOAD_DEVICE_FUNCTION(name)                                     \
  handles->functions().name = reinterpret_cast<PFN_##name>(                         \
      handles->instance_functions().vkGetDeviceProcAddr(handles->device(), #name)); \
  if (handles->functions().name == nullptr && missing_function == nullptr) {        \
    missing_function = #name;                                                       \
  }
  PHASE_VULKAN_DEVICE_FUNCTIONS(PHASE_VULKAN_LOAD_DEVICE_FUNCTION)
  PHASE_VULKAN_PUSH_DESCRIPTOR_FUNCTIONS(PHASE_VULKAN_LOAD_DEVICE_FUNCTION)
#undef PHASE_VULKAN_LOAD_DEVICE_FUNCTION
  return missing_function;
}

}  // namespace phase::infrastructure::vulkan
