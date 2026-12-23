#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

#include <stdexcept>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_result_validator.h"
#include "infrastructure/vulkan/pipeline/spirv_no_contraction_remover.h"

namespace phase::infrastructure::vulkan {

VulkanShaderModule::VulkanShaderModule(const VulkanDeviceHandles& handles, const VulkanSpirv& spirv)
    : handles_(handles) {
  if (spirv.words() == nullptr || spirv.word_count() == 0) {
    throw std::invalid_argument("A shader module needs SPIR-V words.");
  }
  const std::vector<std::uint32_t> words = handles.driver_id() == VK_DRIVER_ID_MOLTENVK
                                               ? SpirvNoContractionRemover::Run(spirv)
                                               : std::vector<std::uint32_t>();
  VkShaderModuleCreateInfo module_info{};
  module_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  module_info.codeSize =
      (words.empty() ? spirv.word_count() : words.size()) * sizeof(std::uint32_t);
  module_info.pCode = words.empty() ? spirv.words() : words.data();
  VulkanResultValidator::Run(
      handles.functions().vkCreateShaderModule(handles.device(), &module_info, nullptr, &module_),
      "vkCreateShaderModule");
}

VulkanShaderModule::~VulkanShaderModule() {
  if (module_ != VK_NULL_HANDLE) {
    handles_.functions().vkDestroyShaderModule(handles_.device(), module_, nullptr);
  }
}

VulkanSpirv::VulkanSpirv(const std::uint32_t* words, std::size_t word_count)
    : words_(words), word_count_(word_count) {}

const std::uint32_t* VulkanSpirv::words() const {
  return words_;
}

std::size_t VulkanSpirv::word_count() const {
  return word_count_;
}

VkShaderModule VulkanShaderModule::module() const {
  return module_;
}

}  // namespace phase::infrastructure::vulkan
