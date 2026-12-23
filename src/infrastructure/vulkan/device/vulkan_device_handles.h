#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_HANDLES_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_HANDLES_H_

#include <cstdint>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_function_table.h"

namespace phase::infrastructure::vulkan {

enum class VulkanQueueRole { kInteractive, kBackground };

class VulkanSubgroupLimits {
 public:
  bool CanRequireComputeSize(std::uint32_t required_size) const;
  bool SetsComputeSize() const;
  std::uint32_t size() const;
  void set_size(std::uint32_t size);
  std::uint32_t min_size() const;
  void set_min_size(std::uint32_t min_size);
  std::uint32_t max_size() const;
  void set_max_size(std::uint32_t max_size);
  VkSubgroupFeatureFlags operations() const;
  void set_operations(VkSubgroupFeatureFlags operations);
  VkShaderStageFlags size_control_stages() const;
  void set_size_control_stages(VkShaderStageFlags size_control_stages);

 private:
  std::uint32_t size_ = 0;
  std::uint32_t min_size_ = 0;
  std::uint32_t max_size_ = 0;
  VkSubgroupFeatureFlags operations_ = 0;
  VkShaderStageFlags size_control_stages_ = 0;
};

class VulkanDeviceHandles {
 public:
  VkQueue QueueFor(VulkanQueueRole role) const;
  const VulkanGlobalFunctions& global_functions() const;
  VulkanGlobalFunctions& global_functions();
  void set_global_functions(const VulkanGlobalFunctions& global_functions);
  const VulkanInstanceFunctions& instance_functions() const;
  VulkanInstanceFunctions& instance_functions();
  void set_instance_functions(const VulkanInstanceFunctions& instance_functions);
  const VulkanDebugUtilsFunctions& debug_utils_functions() const;
  VulkanDebugUtilsFunctions& debug_utils_functions();
  void set_debug_utils_functions(const VulkanDebugUtilsFunctions& debug_utils_functions);
  const VulkanDeviceFunctions& functions() const;
  VulkanDeviceFunctions& functions();
  void set_functions(const VulkanDeviceFunctions& functions);
  VkInstance instance() const;
  void set_instance(VkInstance instance);
  VkDebugUtilsMessengerEXT messenger() const;
  void set_messenger(VkDebugUtilsMessengerEXT messenger);
  VkPhysicalDevice physical_device() const;
  void set_physical_device(VkPhysicalDevice physical_device);
  VkDevice device() const;
  void set_device(VkDevice device);
  std::uint32_t queue_family_index() const;
  void set_queue_family_index(std::uint32_t queue_family_index);
  VkQueue queue() const;
  void set_queue(VkQueue queue);
  VkQueue background_queue() const;
  void set_background_queue(VkQueue background_queue);
  std::uint32_t api_version() const;
  void set_api_version(std::uint32_t api_version);
  const VkPhysicalDeviceMemoryProperties& memory_properties() const;
  VkPhysicalDeviceMemoryProperties& memory_properties();
  void set_memory_properties(const VkPhysicalDeviceMemoryProperties& memory_properties);
  const VkPhysicalDeviceLimits& limits() const;
  VkPhysicalDeviceLimits& limits();
  void set_limits(const VkPhysicalDeviceLimits& limits);
  const VulkanSubgroupLimits& subgroup() const;
  VulkanSubgroupLimits& subgroup();
  void set_subgroup(const VulkanSubgroupLimits& subgroup);
  VkDriverId driver_id() const;
  void set_driver_id(VkDriverId driver_id);
  bool has_memory_budget() const;
  void set_has_memory_budget(bool has_memory_budget);
  bool has_memory_priority() const;
  void set_has_memory_priority(bool has_memory_priority);
  bool is_unified_memory() const;
  void set_is_unified_memory(bool is_unified_memory);

 private:
  VulkanGlobalFunctions global_functions_;
  VulkanInstanceFunctions instance_functions_;
  VulkanDebugUtilsFunctions debug_utils_functions_;
  VulkanDeviceFunctions functions_;
  VkInstance instance_ = VK_NULL_HANDLE;
  VkDebugUtilsMessengerEXT messenger_ = VK_NULL_HANDLE;
  VkPhysicalDevice physical_device_ = VK_NULL_HANDLE;
  VkDevice device_ = VK_NULL_HANDLE;
  std::uint32_t queue_family_index_ = 0;
  VkQueue queue_ = VK_NULL_HANDLE;
  VkQueue background_queue_ = VK_NULL_HANDLE;
  std::uint32_t api_version_ = 0;
  VkPhysicalDeviceMemoryProperties memory_properties_{};
  VkPhysicalDeviceLimits limits_{};
  VulkanSubgroupLimits subgroup_;
  VkDriverId driver_id_ = static_cast<VkDriverId>(0);
  bool has_memory_budget_ = false;
  bool has_memory_priority_ = false;
  bool is_unified_memory_ = false;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_HANDLES_H_
