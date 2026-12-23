#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_GRAPHICS_PIPELINE_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_GRAPHICS_PIPELINE_H_

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/pipeline/vulkan_graphics_pipeline_description.h"
#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"

namespace phase::infrastructure::vulkan {

class VulkanGraphicsPipeline {
 public:
  VulkanGraphicsPipeline(const VulkanPipelineLayout& layout,
                         const VulkanGraphicsPipelineDescription& description,
                         VkPipelineCache cache = VK_NULL_HANDLE);
  ~VulkanGraphicsPipeline();
  VulkanGraphicsPipeline(const VulkanGraphicsPipeline&) = delete;
  VulkanGraphicsPipeline& operator=(const VulkanGraphicsPipeline&) = delete;

  VkPipeline pipeline() const;
  const VulkanPipelineLayout& layout() const;
  const VulkanGraphicsPipelineDescription& description() const;

  void Bind(VkCommandBuffer command_buffer, int width, int height) const;

 private:
  struct FixedStates;

  void CreatePipeline(VkPipelineCache cache);
  static VkPipelineShaderStageCreateInfo CalculateStage(VkShaderStageFlagBits stage,
                                                        VkShaderModule module);
  static void FillFixedStates(const VulkanGraphicsPipelineDescription& description,
                              FixedStates* states);
  static VkPipelineVertexInputStateCreateInfo CalculateVertexInput(
      const VulkanGraphicsPipelineDescription& description);
  static VkPipelineRasterizationStateCreateInfo CalculateRasterization(
      const VulkanGraphicsPipelineDescription& description);
  static VkPipelineDepthStencilStateCreateInfo CalculateDepthStencil(
      const VulkanGraphicsPipelineDescription& description);
  static VkPipelineColorBlendAttachmentState CalculateBlendAttachment(VulkanBlendMode mode);

  const VulkanPipelineLayout& layout_;
  VulkanGraphicsPipelineDescription description_;
  VkPipeline pipeline_ = VK_NULL_HANDLE;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_GRAPHICS_PIPELINE_H_
