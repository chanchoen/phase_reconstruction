#include "infrastructure/vulkan/device/vulkan_instance_creator.h"

#include <array>
#include <cstdint>
#include <stdexcept>

#include "infrastructure/vulkan/device/vulkan_function_loader.h"
#include "infrastructure/vulkan/device/vulkan_instance_layer_settings.h"
#include "infrastructure/vulkan/device/vulkan_result_validator.h"
#include "infrastructure/vulkan/device/vulkan_validation_log.h"

namespace phase::infrastructure::vulkan {

VkResult VulkanInstanceCreator::Run(
    const VulkanInstanceExtensionSelection& selection,
    PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address,
    bool uses_metal_argument_buffers, VulkanValidationLog* validation_log,
    VulkanDeviceHandles* handles) {
  VkDebugUtilsMessengerCreateInfoEXT messenger_info = MessengerInfo(validation_log);
  const VulkanInstanceLayerSettings layer_settings(selection, uses_metal_argument_buffers);
  VkLayerSettingsCreateInfoEXT layer_settings_info = LayerSettingsInfo(layer_settings);
  const VkDirectDriverLoadingInfoLUNARG driver_info =
      DirectDriverInfo(driver_get_instance_proc_address);
  VkDirectDriverLoadingListLUNARG driver_list = DirectDriverList(driver_info);
  const VkApplicationInfo application = ApplicationInfo();
  const std::vector<const char*> extension_names = NamesOf(selection.enabled());
  const std::array<const char*, 1> layers = {VulkanInstanceLayerSettings::kValidationLayerName_};
  VkInstanceCreateInfo instance_info{};
  instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  instance_info.pApplicationInfo = &application;
  instance_info.enabledExtensionCount = static_cast<std::uint32_t>(extension_names.size());
  instance_info.ppEnabledExtensionNames = extension_names.data();
  const void* instance_chain = nullptr;
  if (selection.loads_driver_directly()) {
    instance_chain = &driver_list;
  }
  if (selection.uses_validation()) {
    messenger_info.pNext = instance_chain;
    instance_chain = &messenger_info;
    instance_info.enabledLayerCount = static_cast<std::uint32_t>(layers.size());
    instance_info.ppEnabledLayerNames = layers.data();
  }
  if (!layer_settings.settings().empty()) {
    layer_settings_info.pNext = instance_chain;
    instance_chain = &layer_settings_info;
  }
  instance_info.pNext = instance_chain;
  VkInstance instance = VK_NULL_HANDLE;
  const VkResult result =
      handles->global_functions().vkCreateInstance(&instance_info, nullptr, &instance);
  handles->set_instance(result == VK_SUCCESS ? instance : VK_NULL_HANDLE);
  return result;
}

void VulkanInstanceCreator::CreateMessenger(VulkanValidationLog* validation_log,
                                            VulkanDeviceHandles* handles) {
  const char* missing_function = VulkanFunctionLoader::LoadDebugUtilsFunctions(handles);
  if (missing_function != nullptr) {
    throw std::runtime_error(std::string("The Vulkan validation layer lacks ") + missing_function +
                             ".");
  }
  const VkDebugUtilsMessengerCreateInfoEXT messenger_info = MessengerInfo(validation_log);
  VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
  VulkanResultValidator::Run(handles->debug_utils_functions().vkCreateDebugUtilsMessengerEXT(
                                 handles->instance(), &messenger_info, nullptr, &messenger),
                             "vkCreateDebugUtilsMessengerEXT");
  handles->set_messenger(messenger);
}

VkDebugUtilsMessengerCreateInfoEXT VulkanInstanceCreator::MessengerInfo(
    VulkanValidationLog* validation_log) {
  VkDebugUtilsMessengerCreateInfoEXT messenger_info{};
  messenger_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
  messenger_info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                   VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
  messenger_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  messenger_info.pfnUserCallback = &VulkanValidationLog::Record;
  messenger_info.pUserData = validation_log;
  return messenger_info;
}

VkLayerSettingsCreateInfoEXT VulkanInstanceCreator::LayerSettingsInfo(
    const VulkanInstanceLayerSettings& layer_settings) {
  VkLayerSettingsCreateInfoEXT layer_settings_info{};
  layer_settings_info.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
  layer_settings_info.settingCount = static_cast<std::uint32_t>(layer_settings.settings().size());
  layer_settings_info.pSettings = layer_settings.settings().data();
  return layer_settings_info;
}

VkDirectDriverLoadingInfoLUNARG VulkanInstanceCreator::DirectDriverInfo(
    PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address) {
  VkDirectDriverLoadingInfoLUNARG driver_info{};
  driver_info.sType = VK_STRUCTURE_TYPE_DIRECT_DRIVER_LOADING_INFO_LUNARG;
  driver_info.pfnGetInstanceProcAddr = driver_get_instance_proc_address;
  return driver_info;
}

VkDirectDriverLoadingListLUNARG VulkanInstanceCreator::DirectDriverList(
    const VkDirectDriverLoadingInfoLUNARG& driver_info) {
  VkDirectDriverLoadingListLUNARG driver_list{};
  driver_list.sType = VK_STRUCTURE_TYPE_DIRECT_DRIVER_LOADING_LIST_LUNARG;
  driver_list.mode = VK_DIRECT_DRIVER_LOADING_MODE_EXCLUSIVE_LUNARG;
  driver_list.driverCount = 1;
  driver_list.pDrivers = &driver_info;
  return driver_list;
}

VkApplicationInfo VulkanInstanceCreator::ApplicationInfo() {
  VkApplicationInfo application{};
  application.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  application.pApplicationName = kApplicationName_;
  application.pEngineName = kApplicationName_;
  application.apiVersion = VK_API_VERSION_1_3;
  return application;
}

std::vector<const char*> VulkanInstanceCreator::NamesOf(const std::vector<std::string>& names) {
  std::vector<const char*> pointers;
  for (const auto& name : names) {
    pointers.push_back(name.c_str());
  }
  return pointers;
}

}  // namespace phase::infrastructure::vulkan
