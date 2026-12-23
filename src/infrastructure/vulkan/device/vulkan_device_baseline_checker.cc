#include "infrastructure/vulkan/device/vulkan_device_baseline_checker.h"

#include <algorithm>

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

std::string VulkanDeviceBaselineChecker::Run(const VulkanDeviceCapabilities& capabilities) {
  if (capabilities.api_version() < VK_API_VERSION_1_3) {
    return "it supports Vulkan " +
           std::to_string(VK_API_VERSION_MAJOR(capabilities.api_version())) + "." +
           std::to_string(VK_API_VERSION_MINOR(capabilities.api_version())) +
           " (the renderer needs 1.3)";
  }
  if (!capabilities.has_graphics_compute_queue()) {
    return "it has no queue family with graphics and compute";
  }
  if (!capabilities.dynamic_rendering()) {
    return "it lacks the dynamicRendering feature";
  }
  if (!capabilities.synchronization2()) {
    return "it lacks the synchronization2 feature";
  }
  if (!capabilities.maintenance4()) {
    return "it lacks the maintenance4 feature";
  }
  if (!capabilities.timeline_semaphore()) {
    return "it lacks the timelineSemaphore feature";
  }
  if (!capabilities.storage_image_write_without_format()) {
    return "it lacks the shaderStorageImageWriteWithoutFormat feature";
  }
  if (!HasExtension(capabilities, kPushDescriptorExtension_)) {
    return std::string("it lacks the ") + kPushDescriptorExtension_ + " extension";
  }
  if ((capabilities.subgroup_stages() & VK_SHADER_STAGE_COMPUTE_BIT) == 0) {
    return "it offers no subgroup operations in compute shaders";
  }
  if ((capabilities.subgroup_operations() & kRequiredSubgroupOperations_) !=
      kRequiredSubgroupOperations_) {
    return "it lacks the basic, ballot, shuffle or arithmetic subgroup operations";
  }
  if (capabilities.subgroup_size() < kMinimumSubgroupSize_ ||
      capabilities.subgroup_size() > kMaximumSubgroupSize_ ||
      (capabilities.subgroup_size() & (capabilities.subgroup_size() - 1)) != 0) {
    return "its subgroup size " + std::to_string(capabilities.subgroup_size()) +
           " is not a power of two between " + std::to_string(kMinimumSubgroupSize_) + " and " +
           std::to_string(kMaximumSubgroupSize_);
  }
  if (!CanRequireComputeSubgroupSize(capabilities)) {
    return "it cannot run compute shaders with full " +
           std::to_string(kRequiredComputeSubgroupSize_) + "-wide subgroups";
  }
  return "";
}

bool VulkanDeviceBaselineChecker::CanRequireComputeSubgroupSize(
    const VulkanDeviceCapabilities& capabilities) {
  if (!capabilities.subgroup_size_control() || !capabilities.compute_full_subgroups()) {
    return false;
  }
  VulkanSubgroupLimits limits;
  limits.set_size(capabilities.subgroup_size());
  limits.set_min_size(capabilities.min_subgroup_size());
  limits.set_max_size(capabilities.max_subgroup_size());
  limits.set_size_control_stages(capabilities.required_subgroup_size_stages());
  return limits.CanRequireComputeSize(kRequiredComputeSubgroupSize_);
}

std::vector<std::string> VulkanDeviceBaselineChecker::EnabledExtensions(
    const VulkanDeviceCapabilities& capabilities, const std::vector<std::string>& optional) {
  std::vector<std::string> enabled = {kPushDescriptorExtension_};
  for (const auto& name : {kPortabilitySubsetExtension_, kMemoryBudgetExtension_}) {
    if (HasExtension(capabilities, name)) {
      enabled.emplace_back(name);
    }
  }
  AddMemoryPriorityExtensions(capabilities, &enabled);
  for (const auto& name : optional) {
    if (HasExtension(capabilities, name) &&
        std::find(enabled.begin(), enabled.end(), name) == enabled.end()) {
      enabled.push_back(name);
    }
  }
  return enabled;
}

void VulkanDeviceBaselineChecker::AddMemoryPriorityExtensions(
    const VulkanDeviceCapabilities& capabilities, std::vector<std::string>* enabled) {
  if (!capabilities.memory_priority()) {
    return;
  }
  enabled->emplace_back(kMemoryPriorityExtension_);
  if (capabilities.pageable_device_local_memory()) {
    enabled->emplace_back(kPageableDeviceLocalMemoryExtension_);
  }
}

bool VulkanDeviceBaselineChecker::HasExtension(const VulkanDeviceCapabilities& capabilities,
                                               const std::string& name) {
  return std::find(capabilities.device_extensions().begin(), capabilities.device_extensions().end(),
                   name) != capabilities.device_extensions().end();
}

}  // namespace phase::infrastructure::vulkan
