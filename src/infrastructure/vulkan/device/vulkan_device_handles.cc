#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

const VulkanGlobalFunctions& VulkanDeviceHandles::global_functions() const {
  return global_functions_;
}

VulkanGlobalFunctions& VulkanDeviceHandles::global_functions() {
  return global_functions_;
}

void VulkanDeviceHandles::set_global_functions(const VulkanGlobalFunctions& global_functions) {
  global_functions_ = global_functions;
}

const VulkanInstanceFunctions& VulkanDeviceHandles::instance_functions() const {
  return instance_functions_;
}

VulkanInstanceFunctions& VulkanDeviceHandles::instance_functions() {
  return instance_functions_;
}

void VulkanDeviceHandles::set_instance_functions(
    const VulkanInstanceFunctions& instance_functions) {
  instance_functions_ = instance_functions;
}

const VulkanDebugUtilsFunctions& VulkanDeviceHandles::debug_utils_functions() const {
  return debug_utils_functions_;
}

VulkanDebugUtilsFunctions& VulkanDeviceHandles::debug_utils_functions() {
  return debug_utils_functions_;
}

void VulkanDeviceHandles::set_debug_utils_functions(
    const VulkanDebugUtilsFunctions& debug_utils_functions) {
  debug_utils_functions_ = debug_utils_functions;
}

const VulkanDeviceFunctions& VulkanDeviceHandles::functions() const {
  return functions_;
}

VulkanDeviceFunctions& VulkanDeviceHandles::functions() {
  return functions_;
}

void VulkanDeviceHandles::set_functions(const VulkanDeviceFunctions& functions) {
  functions_ = functions;
}

VkInstance VulkanDeviceHandles::instance() const {
  return instance_;
}

void VulkanDeviceHandles::set_instance(VkInstance instance) {
  instance_ = instance;
}

VkDebugUtilsMessengerEXT VulkanDeviceHandles::messenger() const {
  return messenger_;
}

void VulkanDeviceHandles::set_messenger(VkDebugUtilsMessengerEXT messenger) {
  messenger_ = messenger;
}

VkPhysicalDevice VulkanDeviceHandles::physical_device() const {
  return physical_device_;
}

void VulkanDeviceHandles::set_physical_device(VkPhysicalDevice physical_device) {
  physical_device_ = physical_device;
}

VkDevice VulkanDeviceHandles::device() const {
  return device_;
}

void VulkanDeviceHandles::set_device(VkDevice device) {
  device_ = device;
}

std::uint32_t VulkanDeviceHandles::queue_family_index() const {
  return queue_family_index_;
}

void VulkanDeviceHandles::set_queue_family_index(std::uint32_t queue_family_index) {
  queue_family_index_ = queue_family_index;
}

VkQueue VulkanDeviceHandles::queue() const {
  return queue_;
}

void VulkanDeviceHandles::set_queue(VkQueue queue) {
  queue_ = queue;
}

VkQueue VulkanDeviceHandles::background_queue() const {
  return background_queue_;
}

void VulkanDeviceHandles::set_background_queue(VkQueue background_queue) {
  background_queue_ = background_queue;
}

std::uint32_t VulkanDeviceHandles::api_version() const {
  return api_version_;
}

void VulkanDeviceHandles::set_api_version(std::uint32_t api_version) {
  api_version_ = api_version;
}

const VkPhysicalDeviceMemoryProperties& VulkanDeviceHandles::memory_properties() const {
  return memory_properties_;
}

VkPhysicalDeviceMemoryProperties& VulkanDeviceHandles::memory_properties() {
  return memory_properties_;
}

void VulkanDeviceHandles::set_memory_properties(
    const VkPhysicalDeviceMemoryProperties& memory_properties) {
  memory_properties_ = memory_properties;
}

const VkPhysicalDeviceLimits& VulkanDeviceHandles::limits() const {
  return limits_;
}

VkPhysicalDeviceLimits& VulkanDeviceHandles::limits() {
  return limits_;
}

void VulkanDeviceHandles::set_limits(const VkPhysicalDeviceLimits& limits) {
  limits_ = limits;
}

const VulkanSubgroupLimits& VulkanDeviceHandles::subgroup() const {
  return subgroup_;
}

VulkanSubgroupLimits& VulkanDeviceHandles::subgroup() {
  return subgroup_;
}

void VulkanDeviceHandles::set_subgroup(const VulkanSubgroupLimits& subgroup) {
  subgroup_ = subgroup;
}

VkDriverId VulkanDeviceHandles::driver_id() const {
  return driver_id_;
}

void VulkanDeviceHandles::set_driver_id(VkDriverId driver_id) {
  driver_id_ = driver_id;
}

bool VulkanDeviceHandles::has_memory_budget() const {
  return has_memory_budget_;
}

void VulkanDeviceHandles::set_has_memory_budget(bool has_memory_budget) {
  has_memory_budget_ = has_memory_budget;
}

bool VulkanDeviceHandles::has_memory_priority() const {
  return has_memory_priority_;
}

void VulkanDeviceHandles::set_has_memory_priority(bool has_memory_priority) {
  has_memory_priority_ = has_memory_priority;
}

bool VulkanDeviceHandles::is_unified_memory() const {
  return is_unified_memory_;
}

void VulkanDeviceHandles::set_is_unified_memory(bool is_unified_memory) {
  is_unified_memory_ = is_unified_memory;
}

std::uint32_t VulkanSubgroupLimits::size() const {
  return size_;
}

void VulkanSubgroupLimits::set_size(std::uint32_t size) {
  size_ = size;
}

std::uint32_t VulkanSubgroupLimits::min_size() const {
  return min_size_;
}

void VulkanSubgroupLimits::set_min_size(std::uint32_t min_size) {
  min_size_ = min_size;
}

std::uint32_t VulkanSubgroupLimits::max_size() const {
  return max_size_;
}

void VulkanSubgroupLimits::set_max_size(std::uint32_t max_size) {
  max_size_ = max_size;
}

VkSubgroupFeatureFlags VulkanSubgroupLimits::operations() const {
  return operations_;
}

void VulkanSubgroupLimits::set_operations(VkSubgroupFeatureFlags operations) {
  operations_ = operations;
}

VkShaderStageFlags VulkanSubgroupLimits::size_control_stages() const {
  return size_control_stages_;
}

void VulkanSubgroupLimits::set_size_control_stages(VkShaderStageFlags size_control_stages) {
  size_control_stages_ = size_control_stages;
}

bool VulkanSubgroupLimits::CanRequireComputeSize(std::uint32_t required_size) const {
  if (SetsComputeSize()) {
    return required_size >= min_size_ && required_size <= max_size_;
  }
  return required_size == size_;
}

bool VulkanSubgroupLimits::SetsComputeSize() const {
  return (size_control_stages_ & VK_SHADER_STAGE_COMPUTE_BIT) != 0;
}

VkQueue VulkanDeviceHandles::QueueFor(VulkanQueueRole role) const {
  return role == VulkanQueueRole::kBackground && background_queue_ != VK_NULL_HANDLE
             ? background_queue_
             : queue_;
}

}  // namespace phase::infrastructure::vulkan
