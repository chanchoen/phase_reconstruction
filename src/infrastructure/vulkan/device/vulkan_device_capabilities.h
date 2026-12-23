#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CAPABILITIES_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CAPABILITIES_H_

#include <cstdint>
#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanDeviceCapabilities {
 public:
  std::uint32_t api_version() const;
  void set_api_version(std::uint32_t api_version);
  bool has_graphics_compute_queue() const;
  void set_has_graphics_compute_queue(bool has_graphics_compute_queue);
  bool dynamic_rendering() const;
  void set_dynamic_rendering(bool dynamic_rendering);
  bool synchronization2() const;
  void set_synchronization2(bool synchronization2);
  bool timeline_semaphore() const;
  void set_timeline_semaphore(bool timeline_semaphore);
  bool storage_image_write_without_format() const;
  void set_storage_image_write_without_format(bool storage_image_write_without_format);
  bool maintenance4() const;
  void set_maintenance4(bool maintenance4);
  bool memory_priority() const;
  void set_memory_priority(bool memory_priority);
  bool pageable_device_local_memory() const;
  void set_pageable_device_local_memory(bool pageable_device_local_memory);
  VkSubgroupFeatureFlags subgroup_operations() const;
  void set_subgroup_operations(VkSubgroupFeatureFlags subgroup_operations);
  VkShaderStageFlags subgroup_stages() const;
  void set_subgroup_stages(VkShaderStageFlags subgroup_stages);
  std::uint32_t subgroup_size() const;
  void set_subgroup_size(std::uint32_t subgroup_size);
  std::uint32_t min_subgroup_size() const;
  void set_min_subgroup_size(std::uint32_t min_subgroup_size);
  std::uint32_t max_subgroup_size() const;
  void set_max_subgroup_size(std::uint32_t max_subgroup_size);
  VkShaderStageFlags required_subgroup_size_stages() const;
  void set_required_subgroup_size_stages(VkShaderStageFlags required_subgroup_size_stages);
  bool subgroup_size_control() const;
  void set_subgroup_size_control(bool subgroup_size_control);
  bool compute_full_subgroups() const;
  void set_compute_full_subgroups(bool compute_full_subgroups);
  const std::vector<std::string>& device_extensions() const;
  std::vector<std::string>& device_extensions();
  void set_device_extensions(const std::vector<std::string>& device_extensions);

 private:
  std::uint32_t api_version_ = 0;
  bool has_graphics_compute_queue_ = false;
  bool dynamic_rendering_ = false;
  bool synchronization2_ = false;
  bool timeline_semaphore_ = false;
  bool storage_image_write_without_format_ = false;
  bool maintenance4_ = false;
  bool memory_priority_ = false;
  bool pageable_device_local_memory_ = false;
  VkSubgroupFeatureFlags subgroup_operations_ = 0;
  VkShaderStageFlags subgroup_stages_ = 0;
  std::uint32_t subgroup_size_ = 0;
  std::uint32_t min_subgroup_size_ = 0;
  std::uint32_t max_subgroup_size_ = 0;
  VkShaderStageFlags required_subgroup_size_stages_ = 0;
  bool subgroup_size_control_ = false;
  bool compute_full_subgroups_ = false;
  std::vector<std::string> device_extensions_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CAPABILITIES_H_
