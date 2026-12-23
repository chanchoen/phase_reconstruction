#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"

#include <stdexcept>
#include <string>

#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

std::size_t VulkanPipelineLayoutDescription::IndexOfBinding(std::uint32_t binding) const {
  for (std::size_t index = 0; index < bindings_.size(); ++index) {
    if (BindingNumber(index) == binding) {
      return index;
    }
  }
  throw std::out_of_range("The pipeline layout has no binding " + std::to_string(binding) + ".");
}

VulkanPipelineLayout::VulkanPipelineLayout(const VulkanDeviceHandles& handles,
                                           const VulkanPipelineLayoutDescription& description)
    : handles_(handles), description_(description) {
  if (description.push_constant_bytes() % sizeof(std::uint32_t) != 0 ||
      description.push_constant_bytes() > handles.limits().maxPushConstantsSize) {
    throw std::invalid_argument(
        "The push-constant size must be a multiple of 4 bytes within the device limit.");
  }
  if (!description.binding_numbers().empty() &&
      description.binding_numbers().size() != description.bindings().size()) {
    throw std::invalid_argument("Every descriptor of a pipeline layout needs a binding number.");
  }
  const VulkanDeviceFunctions& functions = handles.functions();
  try {
    std::vector<VkDescriptorSetLayoutBinding> bindings(description.bindings().size());
    for (std::size_t binding = 0; binding < bindings.size(); ++binding) {
      bindings[binding].binding = description.BindingNumber(binding);
      bindings[binding].descriptorType = description.bindings()[binding];
      bindings[binding].descriptorCount = 1;
      bindings[binding].stageFlags = description.stages();
    }
    VkDescriptorSetLayoutCreateInfo set_layout_info{};
    set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    set_layout_info.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    set_layout_info.bindingCount = static_cast<std::uint32_t>(bindings.size());
    set_layout_info.pBindings = bindings.data();
    VulkanResultValidator::Run(functions.vkCreateDescriptorSetLayout(
                                   handles.device(), &set_layout_info, nullptr, &set_layout_),
                               "vkCreateDescriptorSetLayout");
    const VkPushConstantRange push_constant_range{description.stages(), 0,
                                                  description.push_constant_bytes()};
    VkPipelineLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layout_info.setLayoutCount = 1;
    layout_info.pSetLayouts = &set_layout_;
    layout_info.pushConstantRangeCount = description.push_constant_bytes() > 0 ? 1 : 0;
    layout_info.pPushConstantRanges = &push_constant_range;
    VulkanResultValidator::Run(
        functions.vkCreatePipelineLayout(handles.device(), &layout_info, nullptr, &layout_),
        "vkCreatePipelineLayout");
  } catch (...) {
    Release();
    throw;
  }
}

VulkanPipelineLayout::~VulkanPipelineLayout() {
  Release();
}

void VulkanPipelineLayout::PushConstants(VkCommandBuffer command_buffer, const void* data,
                                         std::uint32_t bytes) const {
  if (bytes != description_.push_constant_bytes()) {
    throw std::invalid_argument("The push constants differ from the pipeline layout's size.");
  }
  if (bytes == 0) {
    return;
  }
  handles_.functions().vkCmdPushConstants(command_buffer, layout_, description_.stages(), 0, bytes,
                                          data);
}

void VulkanPipelineLayout::Release() noexcept {
  const VulkanDeviceFunctions& functions = handles_.functions();
  if (layout_ != VK_NULL_HANDLE) {
    functions.vkDestroyPipelineLayout(handles_.device(), layout_, nullptr);
    layout_ = VK_NULL_HANDLE;
  }
  if (set_layout_ != VK_NULL_HANDLE) {
    functions.vkDestroyDescriptorSetLayout(handles_.device(), set_layout_, nullptr);
    set_layout_ = VK_NULL_HANDLE;
  }
}

VulkanPipelineLayoutDescription::VulkanPipelineLayoutDescription(
    const std::vector<VkDescriptorType>& bindings, VkShaderStageFlags stages,
    std::uint32_t push_constant_bytes, const std::vector<std::uint32_t>& binding_numbers)
    : bindings_(bindings),
      stages_(stages),
      push_constant_bytes_(push_constant_bytes),
      binding_numbers_(binding_numbers) {}

const std::vector<VkDescriptorType>& VulkanPipelineLayoutDescription::bindings() const {
  return bindings_;
}

VkShaderStageFlags VulkanPipelineLayoutDescription::stages() const {
  return stages_;
}

std::uint32_t VulkanPipelineLayoutDescription::push_constant_bytes() const {
  return push_constant_bytes_;
}

const std::vector<std::uint32_t>& VulkanPipelineLayoutDescription::binding_numbers() const {
  return binding_numbers_;
}

void VulkanPipelineLayoutDescription::set_bindings(const std::vector<VkDescriptorType>& bindings) {
  bindings_ = bindings;
}

void VulkanPipelineLayoutDescription::set_stages(VkShaderStageFlags stages) {
  stages_ = stages;
}

void VulkanPipelineLayoutDescription::set_push_constant_bytes(std::uint32_t push_constant_bytes) {
  push_constant_bytes_ = push_constant_bytes;
}

void VulkanPipelineLayoutDescription::set_binding_numbers(
    const std::vector<std::uint32_t>& binding_numbers) {
  binding_numbers_ = binding_numbers;
}

std::uint32_t VulkanPipelineLayoutDescription::BindingNumber(std::size_t index) const {
  return binding_numbers_.empty() ? static_cast<std::uint32_t>(index) : binding_numbers_.at(index);
}

VkPipelineLayout VulkanPipelineLayout::layout() const {
  return layout_;
}

VkDescriptorSetLayout VulkanPipelineLayout::set_layout() const {
  return set_layout_;
}

const VulkanPipelineLayoutDescription& VulkanPipelineLayout::description() const {
  return description_;
}

const VulkanDeviceHandles& VulkanPipelineLayout::handles() const {
  return handles_;
}

}  // namespace phase::infrastructure::vulkan
