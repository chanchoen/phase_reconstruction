#include "infrastructure/vulkan/pipeline/vulkan_compute_pipeline.h"

#include <stdexcept>
#include <string>

#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

VulkanComputePipeline::VulkanComputePipeline(
    const VulkanPipelineLayout& layout, const VulkanSpirv& spirv,
    const std::vector<std::uint32_t>& specialization_constants, VkPipelineCache cache,
    std::uint32_t required_subgroup_size)
    : layout_(layout) {
  if ((layout.description().stages() & VK_SHADER_STAGE_COMPUTE_BIT) == 0) {
    throw std::invalid_argument("A compute pipeline needs a compute pipeline layout.");
  }
  const VulkanDeviceHandles& handles = layout.handles();
  if (required_subgroup_size != 0 &&
      !handles.subgroup().CanRequireComputeSize(required_subgroup_size)) {
    throw std::invalid_argument("The Vulkan device cannot pin compute subgroups to " +
                                std::to_string(required_subgroup_size) + " invocations.");
  }
  const VulkanShaderModule shader(handles, spirv);
  std::vector<VkSpecializationMapEntry> entries(specialization_constants.size());
  for (std::size_t index = 0; index < entries.size(); ++index) {
    entries[index].constantID = static_cast<std::uint32_t>(index);
    entries[index].offset = static_cast<std::uint32_t>(index * sizeof(std::uint32_t));
    entries[index].size = sizeof(std::uint32_t);
  }
  VkSpecializationInfo specialization{};
  specialization.mapEntryCount = static_cast<std::uint32_t>(entries.size());
  specialization.pMapEntries = entries.data();
  specialization.dataSize = specialization_constants.size() * sizeof(std::uint32_t);
  specialization.pData = specialization_constants.data();
  VkComputePipelineCreateInfo pipeline_info{};
  pipeline_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
  pipeline_info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  pipeline_info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
  pipeline_info.stage.module = shader.module();
  pipeline_info.stage.pName = "main";
  pipeline_info.stage.pSpecializationInfo = entries.empty() ? nullptr : &specialization;
  VkPipelineShaderStageRequiredSubgroupSizeCreateInfo required_size{};
  if (required_subgroup_size != 0) {
    pipeline_info.stage.flags |= VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT;
  }
  if (required_subgroup_size != 0 && handles.subgroup().SetsComputeSize()) {
    required_size.sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO;
    required_size.requiredSubgroupSize = required_subgroup_size;
    pipeline_info.stage.pNext = &required_size;
  }
  pipeline_info.layout = layout.layout();
  VulkanResultValidator::Run(handles.functions().vkCreateComputePipelines(
                                 handles.device(), cache, 1, &pipeline_info, nullptr, &pipeline_),
                             "vkCreateComputePipelines");
}

VulkanComputePipeline::~VulkanComputePipeline() {
  if (pipeline_ != VK_NULL_HANDLE) {
    const VulkanDeviceHandles& handles = layout_.handles();
    handles.functions().vkDestroyPipeline(handles.device(), pipeline_, nullptr);
  }
}

void VulkanComputePipeline::Bind(VkCommandBuffer command_buffer) const {
  layout_.handles().functions().vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_COMPUTE,
                                                  pipeline_);
}

void VulkanComputePipeline::Dispatch(VkCommandBuffer command_buffer, std::uint32_t group_count_x,
                                     std::uint32_t group_count_y,
                                     std::uint32_t group_count_z) const {
  const VulkanDeviceHandles& handles = layout_.handles();
  const std::uint32_t* limits = handles.limits().maxComputeWorkGroupCount;
  if (group_count_x > limits[0] || group_count_y > limits[1] || group_count_z > limits[2]) {
    throw std::invalid_argument("The dispatch is larger than the Vulkan device allows.");
  }
  if (group_count_x == 0 || group_count_y == 0 || group_count_z == 0) {
    return;
  }
  handles.functions().vkCmdDispatch(command_buffer, group_count_x, group_count_y, group_count_z);
}

void VulkanComputePipeline::DispatchIndirect(VkCommandBuffer command_buffer,
                                             VkBuffer arguments) const {
  layout_.handles().functions().vkCmdDispatchIndirect(command_buffer, arguments, 0);
}

std::uint32_t VulkanComputePipeline::GroupCount(std::uint64_t item_count,
                                                std::uint32_t group_size) {
  if (group_size == 0) {
    throw std::invalid_argument("A workgroup needs at least one invocation.");
  }
  return static_cast<std::uint32_t>((item_count + group_size - 1) / group_size);
}

VkPipeline VulkanComputePipeline::pipeline() const {
  return pipeline_;
}

const VulkanPipelineLayout& VulkanComputePipeline::layout() const {
  return layout_;
}

}  // namespace phase::infrastructure::vulkan
