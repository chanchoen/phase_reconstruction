#include "infrastructure/vulkan/device/vulkan_logical_device_creator.h"

#include <algorithm>
#include <array>
#include <stdexcept>

#include "infrastructure/vulkan/device/vulkan_device_baseline_checker.h"
#include "infrastructure/vulkan/device/vulkan_function_loader.h"
#include "infrastructure/vulkan/device/vulkan_queue_family_calculator.h"
#include "infrastructure/vulkan/device/vulkan_result_validator.h"
#include "infrastructure/vulkan/device/vulkan_unified_memory_calculator.h"

namespace phase::infrastructure::vulkan {

void VulkanLogicalDeviceCreator::Run(const VulkanDeviceCandidate& candidate,
                                     const std::vector<std::string>& extensions,
                                     VulkanDeviceHandles* handles) {
  const std::uint32_t queue_count =
      VulkanQueueFamilyCalculator::QueueCountOf(candidate.queue_count());
  CreateDevice(candidate, extensions, queue_count, handles);
  LoadDeviceFunctions(candidate, handles);
  handles->set_physical_device(candidate.physical_device());
  handles->set_queue_family_index(candidate.queue_family_index());
  RetrieveQueues(candidate, queue_count, handles);
  ReadDeviceLimits(candidate, extensions, handles);
}

void VulkanLogicalDeviceCreator::CreateDevice(const VulkanDeviceCandidate& candidate,
                                              const std::vector<std::string>& extensions,
                                              std::uint32_t queue_count,
                                              VulkanDeviceHandles* handles) {
  const std::array<float, VulkanQueueFamilyCalculator::kMaximumQueueCount_> queue_priorities = {
      kInteractiveQueuePriority_, kBackgroundQueuePriority_};
  VkDeviceQueueCreateInfo queue_info{};
  queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  queue_info.queueFamilyIndex = candidate.queue_family_index();
  queue_info.queueCount = queue_count;
  queue_info.pQueuePriorities = queue_priorities.data();
  VkPhysicalDeviceVulkan13Features features13{};
  features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
  features13.dynamicRendering = VK_TRUE;
  features13.synchronization2 = VK_TRUE;
  features13.maintenance4 = VK_TRUE;
  features13.shaderDemoteToHelperInvocation = VK_TRUE;
  features13.subgroupSizeControl = VK_TRUE;
  features13.computeFullSubgroups = VK_TRUE;
  VkPhysicalDeviceVulkan12Features features12{};
  features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
  features12.pNext = &features13;
  features12.timelineSemaphore = VK_TRUE;
  VkPhysicalDeviceFeatures2 features{};
  features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
  features.pNext = &features12;
  features.features.shaderStorageImageWriteWithoutFormat = VK_TRUE;
  VkPhysicalDeviceMemoryPriorityFeaturesEXT memory_priority{};
  memory_priority.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT;
  memory_priority.memoryPriority = VK_TRUE;
  VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT pageable{};
  pageable.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT;
  pageable.pageableDeviceLocalMemory = VK_TRUE;
  if (HasExtension(extensions, VulkanDeviceBaselineChecker::kMemoryPriorityExtension_)) {
    memory_priority.pNext = features.pNext;
    features.pNext = &memory_priority;
  }
  if (HasExtension(extensions, VulkanDeviceBaselineChecker::kPageableDeviceLocalMemoryExtension_)) {
    pageable.pNext = features.pNext;
    features.pNext = &pageable;
  }
  std::vector<const char*> extension_names;
  for (const auto& name : extensions) {
    extension_names.push_back(name.c_str());
  }
  VkDeviceCreateInfo device_info{};
  device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  device_info.pNext = &features;
  device_info.queueCreateInfoCount = 1;
  device_info.pQueueCreateInfos = &queue_info;
  device_info.enabledExtensionCount = static_cast<std::uint32_t>(extension_names.size());
  device_info.ppEnabledExtensionNames = extension_names.data();
  VkDevice device = VK_NULL_HANDLE;
  VulkanResultValidator::Run(handles->instance_functions().vkCreateDevice(
                                 candidate.physical_device(), &device_info, nullptr, &device),
                             "vkCreateDevice");
  handles->set_device(device);
}

void VulkanLogicalDeviceCreator::LoadDeviceFunctions(const VulkanDeviceCandidate& candidate,
                                                     VulkanDeviceHandles* handles) {
  const char* missing_function = VulkanFunctionLoader::LoadDeviceFunctions(handles);
  if (missing_function == nullptr) {
    return;
  }
  if (handles->functions().vkDestroyDevice == nullptr) {
    handles->set_device(VK_NULL_HANDLE);
  }
  throw std::runtime_error(std::string("The Vulkan device ") + candidate.description().name() +
                           " lacks " + missing_function + ".");
}

void VulkanLogicalDeviceCreator::RetrieveQueues(const VulkanDeviceCandidate& candidate,
                                                std::uint32_t queue_count,
                                                VulkanDeviceHandles* handles) {
  VkQueue queue = VK_NULL_HANDLE;
  handles->functions().vkGetDeviceQueue(handles->device(), candidate.queue_family_index(), 0,
                                        &queue);
  handles->set_queue(queue);
  if (queue_count > 1) {
    VkQueue background_queue = VK_NULL_HANDLE;
    handles->functions().vkGetDeviceQueue(handles->device(), candidate.queue_family_index(), 1,
                                          &background_queue);
    handles->set_background_queue(background_queue);
  }
}

void VulkanLogicalDeviceCreator::ReadDeviceLimits(const VulkanDeviceCandidate& candidate,
                                                  const std::vector<std::string>& extensions,
                                                  VulkanDeviceHandles* handles) {
  handles->instance_functions().vkGetPhysicalDeviceMemoryProperties(candidate.physical_device(),
                                                                    &handles->memory_properties());
  VkPhysicalDeviceProperties properties{};
  handles->instance_functions().vkGetPhysicalDeviceProperties(candidate.physical_device(),
                                                              &properties);
  handles->set_limits(properties.limits);
  handles->set_api_version(properties.apiVersion);
  const VulkanDeviceCapabilities& capabilities = candidate.capabilities();
  VulkanSubgroupLimits subgroup;
  subgroup.set_size(capabilities.subgroup_size());
  subgroup.set_operations(capabilities.subgroup_operations());
  subgroup.set_min_size(capabilities.min_subgroup_size());
  subgroup.set_max_size(capabilities.max_subgroup_size());
  subgroup.set_size_control_stages(capabilities.required_subgroup_size_stages());
  handles->set_subgroup(subgroup);
  handles->set_driver_id(candidate.driver_id());
  handles->set_has_memory_budget(
      HasExtension(extensions, VulkanDeviceBaselineChecker::kMemoryBudgetExtension_));
  handles->set_has_memory_priority(
      HasExtension(extensions, VulkanDeviceBaselineChecker::kMemoryPriorityExtension_));
  handles->set_is_unified_memory(
      VulkanUnifiedMemoryCalculator::Run(handles->memory_properties(), properties.deviceType));
}

bool VulkanLogicalDeviceCreator::HasExtension(const std::vector<std::string>& extensions,
                                              const char* name) {
  return std::find(extensions.begin(), extensions.end(), name) != extensions.end();
}

}  // namespace phase::infrastructure::vulkan
