#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_SHADER_MODULE_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_SHADER_MODULE_H_

#include <cstddef>
#include <cstdint>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanSpirv {
 public:
  VulkanSpirv() = default;
  VulkanSpirv(const std::uint32_t* words, std::size_t word_count = 0);
  const std::uint32_t* words() const;
  std::size_t word_count() const;

 private:
  const std::uint32_t* words_ = nullptr;
  std::size_t word_count_ = 0;
};

class VulkanShaderModule {
 public:
  VulkanShaderModule(const VulkanDeviceHandles& handles, const VulkanSpirv& spirv);
  ~VulkanShaderModule();
  VulkanShaderModule(const VulkanShaderModule&) = delete;
  VulkanShaderModule& operator=(const VulkanShaderModule&) = delete;

  VkShaderModule module() const;

 private:
  const VulkanDeviceHandles& handles_;
  VkShaderModule module_ = VK_NULL_HANDLE;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_SHADER_MODULE_H_
