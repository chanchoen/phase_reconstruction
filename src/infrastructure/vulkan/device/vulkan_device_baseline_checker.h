#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_BASELINE_CHECKER_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_BASELINE_CHECKER_H_

#include <cstdint>
#include <string>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_device_capabilities.h"
#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanDeviceBaselineChecker {
 public:
  static constexpr const char* kPushDescriptorExtension_ = "VK_KHR_push_descriptor";
  static constexpr const char* kPortabilitySubsetExtension_ = "VK_KHR_portability_subset";
  static constexpr const char* kMemoryBudgetExtension_ = "VK_EXT_memory_budget";
  static constexpr const char* kMemoryPriorityExtension_ = "VK_EXT_memory_priority";
  static constexpr const char* kPageableDeviceLocalMemoryExtension_ =
      "VK_EXT_pageable_device_local_memory";
  static constexpr std::uint32_t kMinimumSubgroupSize_ = 4;
  static constexpr std::uint32_t kMaximumSubgroupSize_ = 128;
  static constexpr std::uint32_t kRequiredComputeSubgroupSize_ = 32;
  static constexpr VkSubgroupFeatureFlags kRequiredSubgroupOperations_ =
      VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_BALLOT_BIT |
      VK_SUBGROUP_FEATURE_SHUFFLE_BIT | VK_SUBGROUP_FEATURE_ARITHMETIC_BIT;

  static std::string Run(const VulkanDeviceCapabilities& capabilities);

  static std::vector<std::string> EnabledExtensions(const VulkanDeviceCapabilities& capabilities,
                                                    const std::vector<std::string>& optional);

  static bool HasExtension(const VulkanDeviceCapabilities& capabilities, const std::string& name);

 private:
  static bool CanRequireComputeSubgroupSize(const VulkanDeviceCapabilities& capabilities);
  static void AddMemoryPriorityExtensions(const VulkanDeviceCapabilities& capabilities,
                                          std::vector<std::string>* enabled);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_BASELINE_CHECKER_H_
