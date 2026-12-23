#include "infrastructure/vulkan/device/vulkan_device_candidate_enumerator.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>

#include "infrastructure/vulkan/device/vulkan_extension_enumerator.h"
#include "infrastructure/vulkan/device/vulkan_queue_family_calculator.h"
#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

std::vector<VulkanDeviceCandidate> VulkanDeviceCandidateEnumerator::Run(
    const VulkanDeviceHandles& handles) {
  std::vector<VulkanDeviceCandidate> candidates;
  for (auto physical_device : PhysicalDevices(handles)) {
    candidates.push_back(ReadCandidate(handles, physical_device));
  }
  return candidates;
}

std::vector<VkPhysicalDevice> VulkanDeviceCandidateEnumerator::PhysicalDevices(
    const VulkanDeviceHandles& handles) {
  const VulkanInstanceFunctions& functions = handles.instance_functions();
  std::uint32_t count = 0;
  VkResult result = functions.vkEnumeratePhysicalDevices(handles.instance(), &count, nullptr);
  if (result == VK_ERROR_INITIALIZATION_FAILED) {
    return {};
  }
  VulkanResultValidator::Run(result, "vkEnumeratePhysicalDevices");
  std::vector<VkPhysicalDevice> physical_devices(count);
  result =
      functions.vkEnumeratePhysicalDevices(handles.instance(), &count, physical_devices.data());
  if (result != VK_INCOMPLETE) {
    VulkanResultValidator::Run(result, "vkEnumeratePhysicalDevices");
  }
  physical_devices.resize(std::min<std::size_t>(physical_devices.size(), count));
  return physical_devices;
}

VulkanDeviceCandidate VulkanDeviceCandidateEnumerator::ReadCandidate(
    const VulkanDeviceHandles& handles, VkPhysicalDevice physical_device) {
  VulkanDeviceCandidate candidate;
  candidate.set_physical_device(physical_device);
  ReadProperties(handles, &candidate);
  if (candidate.description().api_version() >= VK_API_VERSION_1_1) {
    ReadIdentifiersAndSubgroup(handles, &candidate);
  }
  if (candidate.description().api_version() >= VK_API_VERSION_1_3) {
    ReadFeatures(handles, &candidate);
  }
  ReadQueueFamily(handles, &candidate);
  candidate.description().set_unsuitable_reason(
      VulkanDeviceBaselineChecker::Run(candidate.capabilities()));
  return candidate;
}

void VulkanDeviceCandidateEnumerator::ReadProperties(const VulkanDeviceHandles& handles,
                                                     VulkanDeviceCandidate* candidate) {
  VkPhysicalDeviceProperties properties{};
  handles.instance_functions().vkGetPhysicalDeviceProperties(candidate->physical_device(),
                                                             &properties);
  candidate->description().set_name(properties.deviceName);
  candidate->description().set_api_version(properties.apiVersion);
  candidate->capabilities().set_api_version(properties.apiVersion);
  candidate->description().set_type(TypeOf(properties.deviceType));
}

void VulkanDeviceCandidateEnumerator::ReadIdentifiersAndSubgroup(const VulkanDeviceHandles& handles,
                                                                 VulkanDeviceCandidate* candidate) {
  const std::uint32_t api_version = candidate->description().api_version();
  VkPhysicalDeviceSubgroupProperties subgroup{};
  subgroup.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;
  VkPhysicalDeviceIDProperties identifiers{};
  identifiers.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
  identifiers.pNext = &subgroup;
  VkPhysicalDeviceProperties2 properties2{};
  properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
  properties2.pNext = &identifiers;
  VkPhysicalDeviceSubgroupSizeControlProperties size_control{};
  if (api_version >= VK_API_VERSION_1_3) {
    size_control.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES;
    subgroup.pNext = &size_control;
  }
  VkPhysicalDeviceDriverProperties driver{};
  if (api_version >= VK_API_VERSION_1_2) {
    driver.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
    driver.pNext = properties2.pNext;
    properties2.pNext = &driver;
  }
  handles.instance_functions().vkGetPhysicalDeviceProperties2(candidate->physical_device(),
                                                              &properties2);
  VulkanDeviceDescription& description = candidate->description();
  VulkanDeviceCapabilities& capabilities = candidate->capabilities();
  candidate->set_driver_id(driver.driverID);
  std::copy(std::begin(identifiers.deviceUUID), std::end(identifiers.deviceUUID),
            description.device_uuid().begin());
  if (identifiers.deviceLUIDValid == VK_TRUE) {
    std::array<std::uint8_t, VK_LUID_SIZE> luid{};
    std::copy(std::begin(identifiers.deviceLUID), std::end(identifiers.deviceLUID), luid.begin());
    description.set_adapter_luid(luid);
  }
  capabilities.set_subgroup_operations(subgroup.supportedOperations);
  capabilities.set_subgroup_stages(subgroup.supportedStages);
  capabilities.set_subgroup_size(subgroup.subgroupSize);
  description.set_subgroup_size(subgroup.subgroupSize);
  capabilities.set_min_subgroup_size(
      size_control.minSubgroupSize != 0 ? size_control.minSubgroupSize : subgroup.subgroupSize);
  capabilities.set_max_subgroup_size(
      size_control.maxSubgroupSize != 0 ? size_control.maxSubgroupSize : subgroup.subgroupSize);
  capabilities.set_required_subgroup_size_stages(size_control.requiredSubgroupSizeStages);
}

void VulkanDeviceCandidateEnumerator::ReadFeatures(const VulkanDeviceHandles& handles,
                                                   VulkanDeviceCandidate* candidate) {
  VulkanDeviceCapabilities& capabilities = candidate->capabilities();
  capabilities.device_extensions() =
      VulkanExtensionEnumerator::DeviceExtensionNames(handles, candidate->physical_device());
  VkPhysicalDeviceVulkan13Features features13{};
  features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
  VkPhysicalDeviceVulkan12Features features12{};
  features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
  features12.pNext = &features13;
  VkPhysicalDeviceMemoryPriorityFeaturesEXT memory_priority{};
  memory_priority.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT;
  VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT pageable{};
  pageable.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT;
  VkPhysicalDeviceFeatures2 features{};
  features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
  features.pNext = &features12;
  ChainMemoryPriorityFeatures(capabilities, &features, &memory_priority, &pageable);
  handles.instance_functions().vkGetPhysicalDeviceFeatures2(candidate->physical_device(),
                                                            &features);
  capabilities.set_dynamic_rendering(features13.dynamicRendering == VK_TRUE);
  capabilities.set_synchronization2(features13.synchronization2 == VK_TRUE);
  capabilities.set_maintenance4(features13.maintenance4 == VK_TRUE);
  capabilities.set_timeline_semaphore(features12.timelineSemaphore == VK_TRUE);
  capabilities.set_storage_image_write_without_format(
      features.features.shaderStorageImageWriteWithoutFormat == VK_TRUE);
  capabilities.set_memory_priority(memory_priority.memoryPriority == VK_TRUE);
  capabilities.set_pageable_device_local_memory(pageable.pageableDeviceLocalMemory == VK_TRUE);
  capabilities.set_subgroup_size_control(features13.subgroupSizeControl == VK_TRUE);
  capabilities.set_compute_full_subgroups(features13.computeFullSubgroups == VK_TRUE);
}

void VulkanDeviceCandidateEnumerator::ChainMemoryPriorityFeatures(
    const VulkanDeviceCapabilities& capabilities, VkPhysicalDeviceFeatures2* features,
    VkPhysicalDeviceMemoryPriorityFeaturesEXT* memory_priority,
    VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT* pageable) {
  if (!VulkanDeviceBaselineChecker::HasExtension(
          capabilities, VulkanDeviceBaselineChecker::kMemoryPriorityExtension_)) {
    return;
  }
  memory_priority->pNext = features->pNext;
  features->pNext = memory_priority;
  if (VulkanDeviceBaselineChecker::HasExtension(
          capabilities, VulkanDeviceBaselineChecker::kPageableDeviceLocalMemoryExtension_)) {
    pageable->pNext = features->pNext;
    features->pNext = pageable;
  }
}

void VulkanDeviceCandidateEnumerator::ReadQueueFamily(const VulkanDeviceHandles& handles,
                                                      VulkanDeviceCandidate* candidate) {
  const VulkanInstanceFunctions& functions = handles.instance_functions();
  std::uint32_t family_count = 0;
  functions.vkGetPhysicalDeviceQueueFamilyProperties(candidate->physical_device(), &family_count,
                                                     nullptr);
  std::vector<VkQueueFamilyProperties> families(family_count);
  functions.vkGetPhysicalDeviceQueueFamilyProperties(candidate->physical_device(), &family_count,
                                                     families.data());
  families.resize(family_count);
  const std::optional<std::uint32_t> family = VulkanQueueFamilyCalculator::Run(families);
  if (!family.has_value()) {
    return;
  }
  candidate->set_queue_family_index(*family);
  candidate->set_queue_count(families[*family].queueCount);
  candidate->capabilities().set_has_graphics_compute_queue(true);
}

VulkanDeviceType VulkanDeviceCandidateEnumerator::TypeOf(VkPhysicalDeviceType type) {
  switch (type) {
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
      return VulkanDeviceType::kIntegratedGpu;
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
      return VulkanDeviceType::kDiscreteGpu;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
      return VulkanDeviceType::kVirtualGpu;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
      return VulkanDeviceType::kCpu;
    default:
      return VulkanDeviceType::kOther;
  }
}

VkPhysicalDevice VulkanDeviceCandidate::physical_device() const {
  return physical_device_;
}

void VulkanDeviceCandidate::set_physical_device(VkPhysicalDevice physical_device) {
  physical_device_ = physical_device;
}

const VulkanDeviceDescription& VulkanDeviceCandidate::description() const {
  return description_;
}

VulkanDeviceDescription& VulkanDeviceCandidate::description() {
  return description_;
}

void VulkanDeviceCandidate::set_description(const VulkanDeviceDescription& description) {
  description_ = description;
}

const VulkanDeviceCapabilities& VulkanDeviceCandidate::capabilities() const {
  return capabilities_;
}

VulkanDeviceCapabilities& VulkanDeviceCandidate::capabilities() {
  return capabilities_;
}

void VulkanDeviceCandidate::set_capabilities(const VulkanDeviceCapabilities& capabilities) {
  capabilities_ = capabilities;
}

VkDriverId VulkanDeviceCandidate::driver_id() const {
  return driver_id_;
}

void VulkanDeviceCandidate::set_driver_id(VkDriverId driver_id) {
  driver_id_ = driver_id;
}

std::uint32_t VulkanDeviceCandidate::queue_family_index() const {
  return queue_family_index_;
}

void VulkanDeviceCandidate::set_queue_family_index(std::uint32_t queue_family_index) {
  queue_family_index_ = queue_family_index;
}

std::uint32_t VulkanDeviceCandidate::queue_count() const {
  return queue_count_;
}

void VulkanDeviceCandidate::set_queue_count(std::uint32_t queue_count) {
  queue_count_ = queue_count;
}

}  // namespace phase::infrastructure::vulkan
