#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_DESCRIPTOR_WRITER_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_DESCRIPTOR_WRITER_H_

#include <cstdint>
#include <deque>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"

namespace phase::infrastructure::vulkan {

class VulkanDescriptorWriter {
 public:
  explicit VulkanDescriptorWriter(const VulkanPipelineLayout& layout);

  VulkanDescriptorWriter& Buffer(std::uint32_t binding, VkBuffer buffer, VkDeviceSize offset = 0,
                                 VkDeviceSize range = VK_WHOLE_SIZE);
  VulkanDescriptorWriter& Buffer(std::uint32_t binding, const VulkanBuffer& buffer);
  VulkanDescriptorWriter& StorageImage(std::uint32_t binding, VkImageView view);
  VulkanDescriptorWriter& SampledImage(
      std::uint32_t binding, VkImageView view,
      VkImageLayout layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  VulkanDescriptorWriter& CombinedImageSampler(
      std::uint32_t binding, VkImageView view, VkSampler sampler,
      VkImageLayout layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  void Push(VkCommandBuffer command_buffer, VkPipelineBindPoint bind_point) const;

 private:
  void Append(std::uint32_t binding, const VkDescriptorBufferInfo* buffer_info,
              const VkDescriptorImageInfo* image_info);

  const VulkanPipelineLayout& layout_;
  std::deque<VkDescriptorBufferInfo> buffer_infos_;
  std::deque<VkDescriptorImageInfo> image_infos_;
  std::vector<VkWriteDescriptorSet> writes_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_DESCRIPTOR_WRITER_H_
