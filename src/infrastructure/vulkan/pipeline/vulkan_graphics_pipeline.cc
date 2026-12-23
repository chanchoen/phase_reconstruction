#include "infrastructure/vulkan/pipeline/vulkan_graphics_pipeline.h"

#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

struct VulkanGraphicsPipeline::FixedStates {
  VkPipelineVertexInputStateCreateInfo vertex_input{};
  VkPipelineInputAssemblyStateCreateInfo input_assembly{};
  VkPipelineViewportStateCreateInfo viewport{};
  VkPipelineRasterizationStateCreateInfo rasterization{};
  VkPipelineMultisampleStateCreateInfo multisample{};
  VkPipelineDepthStencilStateCreateInfo depth_stencil{};
  std::vector<VkPipelineColorBlendAttachmentState> blend_attachments;
  VkPipelineColorBlendStateCreateInfo blend{};
  VkDynamicState dynamic_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dynamic{};
  VkPipelineRenderingCreateInfo rendering{};
};

VulkanGraphicsPipeline::VulkanGraphicsPipeline(const VulkanPipelineLayout& layout,
                                               const VulkanGraphicsPipelineDescription& description,
                                               VkPipelineCache cache)
    : layout_(layout), description_(description) {
  if (description.color_formats().empty() && description.depth_format() == VK_FORMAT_UNDEFINED) {
    throw std::invalid_argument("A graphics pipeline needs a color or depth attachment.");
  }
  CreatePipeline(cache);
}

void VulkanGraphicsPipeline::CreatePipeline(VkPipelineCache cache) {
  const VulkanDeviceHandles& handles = layout_.handles();
  const VulkanShaderModule vertex_module(handles, description_.vertex());
  const VulkanShaderModule fragment_module(handles, description_.fragment());
  const VkPipelineShaderStageCreateInfo stages[2] = {
      CalculateStage(VK_SHADER_STAGE_VERTEX_BIT, vertex_module.module()),
      CalculateStage(VK_SHADER_STAGE_FRAGMENT_BIT, fragment_module.module())};
  FixedStates states;
  FillFixedStates(description_, &states);
  VkGraphicsPipelineCreateInfo pipeline_info{};
  pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  pipeline_info.pNext = &states.rendering;
  pipeline_info.stageCount = static_cast<std::uint32_t>(std::size(stages));
  pipeline_info.pStages = stages;
  pipeline_info.pVertexInputState = &states.vertex_input;
  pipeline_info.pInputAssemblyState = &states.input_assembly;
  pipeline_info.pViewportState = &states.viewport;
  pipeline_info.pRasterizationState = &states.rasterization;
  pipeline_info.pMultisampleState = &states.multisample;
  pipeline_info.pDepthStencilState = &states.depth_stencil;
  pipeline_info.pColorBlendState = &states.blend;
  pipeline_info.pDynamicState = &states.dynamic;
  pipeline_info.layout = layout_.layout();
  VulkanResultValidator::Run(handles.functions().vkCreateGraphicsPipelines(
                                 handles.device(), cache, 1, &pipeline_info, nullptr, &pipeline_),
                             "vkCreateGraphicsPipelines");
}

VkPipelineShaderStageCreateInfo VulkanGraphicsPipeline::CalculateStage(VkShaderStageFlagBits stage,
                                                                       VkShaderModule module) {
  VkPipelineShaderStageCreateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  info.stage = stage;
  info.module = module;
  info.pName = "main";
  return info;
}

void VulkanGraphicsPipeline::FillFixedStates(const VulkanGraphicsPipelineDescription& description,
                                             FixedStates* states) {
  states->vertex_input = CalculateVertexInput(description);
  states->input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  states->input_assembly.topology = description.topology();
  states->viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  states->viewport.viewportCount = 1;
  states->viewport.scissorCount = 1;
  states->rasterization = CalculateRasterization(description);
  states->multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  states->multisample.rasterizationSamples = description.samples();
  states->depth_stencil = CalculateDepthStencil(description);
  states->blend_attachments.assign(description.color_formats().size(),
                                   CalculateBlendAttachment(description.blend()));
  states->blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  states->blend.attachmentCount = static_cast<std::uint32_t>(states->blend_attachments.size());
  states->blend.pAttachments = states->blend_attachments.data();
  states->dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  states->dynamic.dynamicStateCount = static_cast<std::uint32_t>(std::size(states->dynamic_states));
  states->dynamic.pDynamicStates = states->dynamic_states;
  states->rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
  states->rendering.colorAttachmentCount =
      static_cast<std::uint32_t>(description.color_formats().size());
  states->rendering.pColorAttachmentFormats = description.color_formats().data();
  states->rendering.depthAttachmentFormat = description.depth_format();
}

VkPipelineVertexInputStateCreateInfo VulkanGraphicsPipeline::CalculateVertexInput(
    const VulkanGraphicsPipelineDescription& description) {
  VkPipelineVertexInputStateCreateInfo vertex_input{};
  vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  vertex_input.vertexBindingDescriptionCount =
      static_cast<std::uint32_t>(description.vertex_bindings().size());
  vertex_input.pVertexBindingDescriptions = description.vertex_bindings().data();
  vertex_input.vertexAttributeDescriptionCount =
      static_cast<std::uint32_t>(description.vertex_attributes().size());
  vertex_input.pVertexAttributeDescriptions = description.vertex_attributes().data();
  return vertex_input;
}

VkPipelineRasterizationStateCreateInfo VulkanGraphicsPipeline::CalculateRasterization(
    const VulkanGraphicsPipelineDescription& description) {
  VkPipelineRasterizationStateCreateInfo rasterization{};
  rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  rasterization.polygonMode = VK_POLYGON_MODE_FILL;
  rasterization.cullMode = description.cull_mode();
  rasterization.frontFace = description.front_face();
  rasterization.lineWidth = 1.0f;
  return rasterization;
}

VkPipelineDepthStencilStateCreateInfo VulkanGraphicsPipeline::CalculateDepthStencil(
    const VulkanGraphicsPipelineDescription& description) {
  const bool has_depth = description.depth_format() != VK_FORMAT_UNDEFINED;
  VkPipelineDepthStencilStateCreateInfo depth_stencil{};
  depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
  depth_stencil.depthTestEnable = has_depth && description.depth_test() ? VK_TRUE : VK_FALSE;
  depth_stencil.depthWriteEnable = has_depth && description.depth_write() ? VK_TRUE : VK_FALSE;
  depth_stencil.depthCompareOp = description.depth_compare();
  depth_stencil.maxDepthBounds = 1.0f;
  return depth_stencil;
}

VkPipelineColorBlendAttachmentState VulkanGraphicsPipeline::CalculateBlendAttachment(
    VulkanBlendMode mode) {
  VkPipelineColorBlendAttachmentState blend_attachment{};
  blend_attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                    VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  switch (mode) {
    case VulkanBlendMode::kOpaque:
      break;
    case VulkanBlendMode::kAlpha:
      blend_attachment.blendEnable = VK_TRUE;
      blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
      blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
      blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;
      break;
    case VulkanBlendMode::kPremultipliedAlpha:
      blend_attachment.blendEnable = VK_TRUE;
      blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
      blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
      blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;
      break;
    case VulkanBlendMode::kAdditive:
      blend_attachment.blendEnable = VK_TRUE;
      blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
      blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
      blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
      blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;
      break;
  }
  return blend_attachment;
}

VulkanGraphicsPipeline::~VulkanGraphicsPipeline() {
  if (pipeline_ != VK_NULL_HANDLE) {
    const VulkanDeviceHandles& handles = layout_.handles();
    handles.functions().vkDestroyPipeline(handles.device(), pipeline_, nullptr);
  }
}

void VulkanGraphicsPipeline::Bind(VkCommandBuffer command_buffer, int width, int height) const {
  const VulkanDeviceFunctions& functions = layout_.handles().functions();
  functions.vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
  const VkViewport viewport{0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height),
                            0.0f, 1.0f};
  functions.vkCmdSetViewport(command_buffer, 0, 1, &viewport);
  const VkRect2D scissor{{0, 0},
                         {static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height)}};
  functions.vkCmdSetScissor(command_buffer, 0, 1, &scissor);
}

VkPipeline VulkanGraphicsPipeline::pipeline() const {
  return pipeline_;
}

const VulkanPipelineLayout& VulkanGraphicsPipeline::layout() const {
  return layout_;
}

const VulkanGraphicsPipelineDescription& VulkanGraphicsPipeline::description() const {
  return description_;
}

}  // namespace phase::infrastructure::vulkan
