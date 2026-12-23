#include "infrastructure/vulkan/pipeline/vulkan_descriptor_writer.h"

#include <algorithm>
#include <stdexcept>

namespace phase::infrastructure::vulkan {

VulkanDescriptorWriter& VulkanDescriptorWriter::Buffer(std::uint32_t binding, VkBuffer buffer,
                                                       VkDeviceSize offset, VkDeviceSize range) {
  if (buffer == VK_NULL_HANDLE) {
    throw std::invalid_argument("A descriptor needs a buffer.");
  }
  const VkDeviceSize largest = layout_.handles().limits().maxStorageBufferRange;
  buffer_infos_.push_back(
      {buffer, offset, range == VK_WHOLE_SIZE ? range : std::min(range, largest)});
  Append(binding, &buffer_infos_.back(), nullptr);
  return *this;
}

VulkanDescriptorWriter& VulkanDescriptorWriter::Buffer(std::uint32_t binding,
                                                       const VulkanBuffer& buffer) {
  return Buffer(binding, buffer.buffer(), 0, buffer.byte_count());
}

VulkanDescriptorWriter& VulkanDescriptorWriter::StorageImage(std::uint32_t binding,
                                                             VkImageView view) {
  image_infos_.push_back({VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL});
  Append(binding, nullptr, &image_infos_.back());
  return *this;
}

VulkanDescriptorWriter& VulkanDescriptorWriter::SampledImage(std::uint32_t binding,
                                                             VkImageView view,
                                                             VkImageLayout layout) {
  image_infos_.push_back({VK_NULL_HANDLE, view, layout});
  Append(binding, nullptr, &image_infos_.back());
  return *this;
}

VulkanDescriptorWriter& VulkanDescriptorWriter::CombinedImageSampler(std::uint32_t binding,
                                                                     VkImageView view,
                                                                     VkSampler sampler,
                                                                     VkImageLayout layout) {
  image_infos_.push_back({sampler, view, layout});
  Append(binding, nullptr, &image_infos_.back());
  return *this;
}

void VulkanDescriptorWriter::Append(std::uint32_t binding,
                                    const VkDescriptorBufferInfo* buffer_info,
                                    const VkDescriptorImageInfo* image_info) {
  const VulkanPipelineLayoutDescription& description = layout_.description();
  const VkDescriptorType type = description.bindings()[description.IndexOfBinding(binding)];
  const bool is_buffer =
      type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER || type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  if (is_buffer != (buffer_info != nullptr)) {
    throw std::invalid_argument("The descriptor kind differs from the layout binding.");
  }
  VkWriteDescriptorSet write{};
  write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstBinding = binding;
  write.descriptorCount = 1;
  write.descriptorType = type;
  write.pBufferInfo = buffer_info;
  write.pImageInfo = image_info;
  writes_.push_back(write);
}

void VulkanDescriptorWriter::Push(VkCommandBuffer command_buffer,
                                  VkPipelineBindPoint bind_point) const {
  if (writes_.size() != layout_.description().bindings().size()) {
    throw std::invalid_argument("Every binding of the pipeline layout needs a descriptor.");
  }
  layout_.handles().functions().vkCmdPushDescriptorSetKHR(
      command_buffer, bind_point, layout_.layout(), 0, static_cast<std::uint32_t>(writes_.size()),
      writes_.data());
}

VulkanDescriptorWriter::VulkanDescriptorWriter(const VulkanPipelineLayout& layout)
    : layout_(layout) {}

}  // namespace phase::infrastructure::vulkan
