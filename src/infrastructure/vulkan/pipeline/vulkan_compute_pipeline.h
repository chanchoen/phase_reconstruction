#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_COMPUTE_PIPELINE_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_COMPUTE_PIPELINE_H_

#include <cstdint>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"
#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::vulkan {

class VulkanComputePipeline {
 public:
  VulkanComputePipeline(const VulkanPipelineLayout& layout, const VulkanSpirv& spirv,
                        const std::vector<std::uint32_t>& specialization_constants = {},
                        VkPipelineCache cache = VK_NULL_HANDLE,
                        std::uint32_t required_subgroup_size = 0);
  ~VulkanComputePipeline();
  VulkanComputePipeline(const VulkanComputePipeline&) = delete;
  VulkanComputePipeline& operator=(const VulkanComputePipeline&) = delete;

  VkPipeline pipeline() const;
  const VulkanPipelineLayout& layout() const;

  void Bind(VkCommandBuffer command_buffer) const;
  void Dispatch(VkCommandBuffer command_buffer, std::uint32_t group_count_x,
                std::uint32_t group_count_y = 1, std::uint32_t group_count_z = 1) const;
  void DispatchIndirect(VkCommandBuffer command_buffer, VkBuffer arguments) const;

  static std::uint32_t GroupCount(std::uint64_t item_count, std::uint32_t group_size);

 private:
  const VulkanPipelineLayout& layout_;
  VkPipeline pipeline_ = VK_NULL_HANDLE;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_COMPUTE_PIPELINE_H_
