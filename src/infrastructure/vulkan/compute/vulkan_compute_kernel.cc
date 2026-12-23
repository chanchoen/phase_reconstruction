#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"

namespace phase::infrastructure::vulkan {

VulkanComputeKernel::VulkanComputeKernel(VulkanDevice& device,
                                         const VulkanComputeKernelDescription& description)
    : name_(description.name()),
      buffer_bindings_(description.buffer_bindings()),
      layout_(device.handles(), {std::vector<VkDescriptorType>(description.buffer_bindings().size(),
                                                               VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
                                 VK_SHADER_STAGE_COMPUTE_BIT, description.push_constant_bytes(),
                                 description.buffer_bindings()}),
      pipeline_(layout_, description.spirv(), description.specialization_constants(),
                device.pipeline_cache(), description.required_subgroup_size()) {}

VulkanComputeKernelDescription::VulkanComputeKernelDescription(
    const std::string& name, const VulkanSpirv& spirv,
    const std::vector<std::uint32_t>& buffer_bindings, std::uint32_t push_constant_bytes,
    const std::vector<std::uint32_t>& specialization_constants,
    std::uint32_t required_subgroup_size)
    : name_(name),
      spirv_(spirv),
      buffer_bindings_(buffer_bindings),
      push_constant_bytes_(push_constant_bytes),
      specialization_constants_(specialization_constants),
      required_subgroup_size_(required_subgroup_size) {}

const std::string& VulkanComputeKernelDescription::name() const {
  return name_;
}

const VulkanSpirv& VulkanComputeKernelDescription::spirv() const {
  return spirv_;
}

const std::vector<std::uint32_t>& VulkanComputeKernelDescription::buffer_bindings() const {
  return buffer_bindings_;
}

std::uint32_t VulkanComputeKernelDescription::push_constant_bytes() const {
  return push_constant_bytes_;
}

const std::vector<std::uint32_t>& VulkanComputeKernelDescription::specialization_constants() const {
  return specialization_constants_;
}

std::uint32_t VulkanComputeKernelDescription::required_subgroup_size() const {
  return required_subgroup_size_;
}

void VulkanComputeKernelDescription::set_name(const std::string& name) {
  name_ = name;
}

void VulkanComputeKernelDescription::set_spirv(const VulkanSpirv& spirv) {
  spirv_ = spirv;
}

void VulkanComputeKernelDescription::set_buffer_bindings(
    const std::vector<std::uint32_t>& buffer_bindings) {
  buffer_bindings_ = buffer_bindings;
}

void VulkanComputeKernelDescription::set_push_constant_bytes(std::uint32_t push_constant_bytes) {
  push_constant_bytes_ = push_constant_bytes;
}

void VulkanComputeKernelDescription::set_specialization_constants(
    const std::vector<std::uint32_t>& specialization_constants) {
  specialization_constants_ = specialization_constants;
}

void VulkanComputeKernelDescription::set_required_subgroup_size(
    std::uint32_t required_subgroup_size) {
  required_subgroup_size_ = required_subgroup_size;
}

const std::string& VulkanComputeKernel::name() const {
  return name_;
}

const VulkanPipelineLayout& VulkanComputeKernel::layout() const {
  return layout_;
}

const VulkanComputePipeline& VulkanComputeKernel::pipeline() const {
  return pipeline_;
}

std::size_t VulkanComputeKernel::storage_buffer_count() const {
  return buffer_bindings_.size();
}

std::uint32_t VulkanComputeKernel::buffer_binding(std::size_t index) const {
  return buffer_bindings_.at(index);
}

}  // namespace phase::infrastructure::vulkan
