#include "infrastructure/vulkan/device/vulkan_device_capabilities.h"

namespace phase::infrastructure::vulkan {

std::uint32_t VulkanDeviceCapabilities::api_version() const {
  return api_version_;
}

void VulkanDeviceCapabilities::set_api_version(std::uint32_t api_version) {
  api_version_ = api_version;
}

bool VulkanDeviceCapabilities::has_graphics_compute_queue() const {
  return has_graphics_compute_queue_;
}

void VulkanDeviceCapabilities::set_has_graphics_compute_queue(bool has_graphics_compute_queue) {
  has_graphics_compute_queue_ = has_graphics_compute_queue;
}

bool VulkanDeviceCapabilities::dynamic_rendering() const {
  return dynamic_rendering_;
}

void VulkanDeviceCapabilities::set_dynamic_rendering(bool dynamic_rendering) {
  dynamic_rendering_ = dynamic_rendering;
}

bool VulkanDeviceCapabilities::synchronization2() const {
  return synchronization2_;
}

void VulkanDeviceCapabilities::set_synchronization2(bool synchronization2) {
  synchronization2_ = synchronization2;
}

bool VulkanDeviceCapabilities::timeline_semaphore() const {
  return timeline_semaphore_;
}

void VulkanDeviceCapabilities::set_timeline_semaphore(bool timeline_semaphore) {
  timeline_semaphore_ = timeline_semaphore;
}

bool VulkanDeviceCapabilities::storage_image_write_without_format() const {
  return storage_image_write_without_format_;
}

void VulkanDeviceCapabilities::set_storage_image_write_without_format(
    bool storage_image_write_without_format) {
  storage_image_write_without_format_ = storage_image_write_without_format;
}

bool VulkanDeviceCapabilities::maintenance4() const {
  return maintenance4_;
}

void VulkanDeviceCapabilities::set_maintenance4(bool maintenance4) {
  maintenance4_ = maintenance4;
}

bool VulkanDeviceCapabilities::memory_priority() const {
  return memory_priority_;
}

void VulkanDeviceCapabilities::set_memory_priority(bool memory_priority) {
  memory_priority_ = memory_priority;
}

bool VulkanDeviceCapabilities::pageable_device_local_memory() const {
  return pageable_device_local_memory_;
}

void VulkanDeviceCapabilities::set_pageable_device_local_memory(bool pageable_device_local_memory) {
  pageable_device_local_memory_ = pageable_device_local_memory;
}

VkSubgroupFeatureFlags VulkanDeviceCapabilities::subgroup_operations() const {
  return subgroup_operations_;
}

void VulkanDeviceCapabilities::set_subgroup_operations(VkSubgroupFeatureFlags subgroup_operations) {
  subgroup_operations_ = subgroup_operations;
}

VkShaderStageFlags VulkanDeviceCapabilities::subgroup_stages() const {
  return subgroup_stages_;
}

void VulkanDeviceCapabilities::set_subgroup_stages(VkShaderStageFlags subgroup_stages) {
  subgroup_stages_ = subgroup_stages;
}

std::uint32_t VulkanDeviceCapabilities::subgroup_size() const {
  return subgroup_size_;
}

void VulkanDeviceCapabilities::set_subgroup_size(std::uint32_t subgroup_size) {
  subgroup_size_ = subgroup_size;
}

std::uint32_t VulkanDeviceCapabilities::min_subgroup_size() const {
  return min_subgroup_size_;
}

void VulkanDeviceCapabilities::set_min_subgroup_size(std::uint32_t min_subgroup_size) {
  min_subgroup_size_ = min_subgroup_size;
}

std::uint32_t VulkanDeviceCapabilities::max_subgroup_size() const {
  return max_subgroup_size_;
}

void VulkanDeviceCapabilities::set_max_subgroup_size(std::uint32_t max_subgroup_size) {
  max_subgroup_size_ = max_subgroup_size;
}

VkShaderStageFlags VulkanDeviceCapabilities::required_subgroup_size_stages() const {
  return required_subgroup_size_stages_;
}

void VulkanDeviceCapabilities::set_required_subgroup_size_stages(
    VkShaderStageFlags required_subgroup_size_stages) {
  required_subgroup_size_stages_ = required_subgroup_size_stages;
}

bool VulkanDeviceCapabilities::subgroup_size_control() const {
  return subgroup_size_control_;
}

void VulkanDeviceCapabilities::set_subgroup_size_control(bool subgroup_size_control) {
  subgroup_size_control_ = subgroup_size_control;
}

bool VulkanDeviceCapabilities::compute_full_subgroups() const {
  return compute_full_subgroups_;
}

void VulkanDeviceCapabilities::set_compute_full_subgroups(bool compute_full_subgroups) {
  compute_full_subgroups_ = compute_full_subgroups;
}

const std::vector<std::string>& VulkanDeviceCapabilities::device_extensions() const {
  return device_extensions_;
}

std::vector<std::string>& VulkanDeviceCapabilities::device_extensions() {
  return device_extensions_;
}

void VulkanDeviceCapabilities::set_device_extensions(
    const std::vector<std::string>& device_extensions) {
  device_extensions_ = device_extensions;
}

}  // namespace phase::infrastructure::vulkan
