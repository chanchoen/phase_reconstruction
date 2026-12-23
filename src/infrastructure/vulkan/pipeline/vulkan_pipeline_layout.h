#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_PIPELINE_LAYOUT_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_PIPELINE_LAYOUT_H_

#include <cstdint>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanPipelineLayoutDescription {
 public:
  std::uint32_t BindingNumber(std::size_t index) const;
  std::size_t IndexOfBinding(std::uint32_t binding) const;
  VulkanPipelineLayoutDescription() = default;
  VulkanPipelineLayoutDescription(const std::vector<VkDescriptorType>& bindings,
                                  VkShaderStageFlags stages = VK_SHADER_STAGE_COMPUTE_BIT,
                                  std::uint32_t push_constant_bytes = 0,
                                  const std::vector<std::uint32_t>& binding_numbers = {});
  const std::vector<VkDescriptorType>& bindings() const;
  VkShaderStageFlags stages() const;
  std::uint32_t push_constant_bytes() const;
  const std::vector<std::uint32_t>& binding_numbers() const;
  void set_bindings(const std::vector<VkDescriptorType>& bindings);
  void set_stages(VkShaderStageFlags stages);
  void set_push_constant_bytes(std::uint32_t push_constant_bytes);
  void set_binding_numbers(const std::vector<std::uint32_t>& binding_numbers);

 private:
  std::vector<VkDescriptorType> bindings_;
  VkShaderStageFlags stages_ = VK_SHADER_STAGE_COMPUTE_BIT;
  std::uint32_t push_constant_bytes_ = 0;
  std::vector<std::uint32_t> binding_numbers_;
};

class VulkanPipelineLayout {
 public:
  VulkanPipelineLayout(const VulkanDeviceHandles& handles,
                       const VulkanPipelineLayoutDescription& description);
  ~VulkanPipelineLayout();
  VulkanPipelineLayout(const VulkanPipelineLayout&) = delete;
  VulkanPipelineLayout& operator=(const VulkanPipelineLayout&) = delete;

  VkPipelineLayout layout() const;
  VkDescriptorSetLayout set_layout() const;
  const VulkanPipelineLayoutDescription& description() const;
  const VulkanDeviceHandles& handles() const;

  void PushConstants(VkCommandBuffer command_buffer, const void* data, std::uint32_t bytes) const;

 private:
  void Release() noexcept;

  const VulkanDeviceHandles& handles_;
  VulkanPipelineLayoutDescription description_;
  VkDescriptorSetLayout set_layout_ = VK_NULL_HANDLE;
  VkPipelineLayout layout_ = VK_NULL_HANDLE;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_PIPELINE_LAYOUT_H_
