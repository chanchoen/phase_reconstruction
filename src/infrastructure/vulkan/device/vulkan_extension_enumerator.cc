#include "infrastructure/vulkan/device/vulkan_extension_enumerator.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

bool VulkanExtensionEnumerator::IsLayerAvailable(const VulkanDeviceHandles& handles,
                                                 const char* layer_name) {
  std::uint32_t count = 0;
  VulkanResultValidator::Run(
      handles.global_functions().vkEnumerateInstanceLayerProperties(&count, nullptr),
      "vkEnumerateInstanceLayerProperties");
  std::vector<VkLayerProperties> layers(count);
  const VkResult result =
      handles.global_functions().vkEnumerateInstanceLayerProperties(&count, layers.data());
  if (result != VK_INCOMPLETE) {
    VulkanResultValidator::Run(result, "vkEnumerateInstanceLayerProperties");
  }
  layers.resize(std::min<std::size_t>(layers.size(), count));
  for (const auto& layer : layers) {
    if (std::strcmp(layer.layerName, layer_name) == 0) {
      return true;
    }
  }
  return false;
}

std::vector<std::string> VulkanExtensionEnumerator::InstanceExtensionNames(
    const VulkanDeviceHandles& handles, const char* layer_name) {
  return InstanceExtensionNamesFrom(
      handles.global_functions().vkEnumerateInstanceExtensionProperties, layer_name);
}

std::vector<std::string> VulkanExtensionEnumerator::DriverInstanceExtensionNames(
    PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address) {
  const PFN_vkEnumerateInstanceExtensionProperties enumerate =
      reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(driver_get_instance_proc_address(
          VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties"));
  if (enumerate == nullptr) {
    return {};
  }
  return InstanceExtensionNamesFrom(enumerate, nullptr);
}

std::vector<std::string> VulkanExtensionEnumerator::DeviceExtensionNames(
    const VulkanDeviceHandles& handles, VkPhysicalDevice physical_device) {
  const VulkanInstanceFunctions& functions = handles.instance_functions();
  std::uint32_t count = 0;
  VulkanResultValidator::Run(
      functions.vkEnumerateDeviceExtensionProperties(physical_device, nullptr, &count, nullptr),
      "vkEnumerateDeviceExtensionProperties");
  std::vector<VkExtensionProperties> extensions(count);
  const VkResult result = functions.vkEnumerateDeviceExtensionProperties(physical_device, nullptr,
                                                                         &count, extensions.data());
  if (result != VK_INCOMPLETE) {
    VulkanResultValidator::Run(result, "vkEnumerateDeviceExtensionProperties");
  }
  extensions.resize(std::min<std::size_t>(extensions.size(), count));
  return NamesOf(extensions);
}

std::vector<std::string> VulkanExtensionEnumerator::InstanceExtensionNamesFrom(
    PFN_vkEnumerateInstanceExtensionProperties enumerate, const char* layer_name) {
  for (int attempt = 1;; ++attempt) {
    std::uint32_t count = 0;
    VkResult result = enumerate(layer_name, &count, nullptr);
    if (result == VK_ERROR_LAYER_NOT_PRESENT) {
      return {};
    }
    std::vector<VkExtensionProperties> extensions;
    if (result == VK_SUCCESS) {
      extensions.resize(count);
      result = enumerate(layer_name, &count, extensions.data());
    }
    if (result == VK_INCOMPLETE && attempt < kEnumerationAttempts_) {
      continue;
    }
    VulkanResultValidator::Run(result, "vkEnumerateInstanceExtensionProperties");
    extensions.resize(std::min<std::size_t>(extensions.size(), count));
    return NamesOf(extensions);
  }
}

std::vector<std::string> VulkanExtensionEnumerator::NamesOf(
    const std::vector<VkExtensionProperties>& extensions) {
  std::vector<std::string> names;
  for (const auto& extension : extensions) {
    names.emplace_back(extension.extensionName);
  }
  return names;
}

}  // namespace phase::infrastructure::vulkan
