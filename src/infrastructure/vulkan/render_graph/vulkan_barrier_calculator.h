#ifndef INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_BARRIER_CALCULATOR_H_
#define INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_BARRIER_CALCULATOR_H_

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"

namespace phase::infrastructure::vulkan {

class VulkanResourceState {
 public:
  bool is_image() const;
  void set_is_image(bool is_image);
  VkImageLayout layout() const;
  void set_layout(VkImageLayout layout);
  bool has_unsynchronized_write() const;
  void set_has_unsynchronized_write(bool has_unsynchronized_write);
  VkPipelineStageFlags2 write_stages() const;
  void set_write_stages(VkPipelineStageFlags2 write_stages);
  VkAccessFlags2 write_access() const;
  void set_write_access(VkAccessFlags2 write_access);
  VkPipelineStageFlags2 read_stages() const;
  void set_read_stages(VkPipelineStageFlags2 read_stages);
  VkPipelineStageFlags2 visible_stages() const;
  void set_visible_stages(VkPipelineStageFlags2 visible_stages);
  VkAccessFlags2 visible_access() const;
  void set_visible_access(VkAccessFlags2 visible_access);

 private:
  bool is_image_ = false;
  VkImageLayout layout_ = VK_IMAGE_LAYOUT_UNDEFINED;
  bool has_unsynchronized_write_ = false;
  VkPipelineStageFlags2 write_stages_ = VK_PIPELINE_STAGE_2_NONE;
  VkAccessFlags2 write_access_ = VK_ACCESS_2_NONE;
  VkPipelineStageFlags2 read_stages_ = VK_PIPELINE_STAGE_2_NONE;
  VkPipelineStageFlags2 visible_stages_ = VK_PIPELINE_STAGE_2_NONE;
  VkAccessFlags2 visible_access_ = VK_ACCESS_2_NONE;
};

class VulkanBarrier {
 public:
  bool is_needed() const;
  void set_is_needed(bool is_needed);
  VkPipelineStageFlags2 src_stages() const;
  void set_src_stages(VkPipelineStageFlags2 src_stages);
  VkAccessFlags2 src_access() const;
  void set_src_access(VkAccessFlags2 src_access);
  VkPipelineStageFlags2 dst_stages() const;
  void set_dst_stages(VkPipelineStageFlags2 dst_stages);
  VkAccessFlags2 dst_access() const;
  void set_dst_access(VkAccessFlags2 dst_access);
  VkImageLayout old_layout() const;
  void set_old_layout(VkImageLayout old_layout);
  VkImageLayout new_layout() const;
  void set_new_layout(VkImageLayout new_layout);

 private:
  bool is_needed_ = false;
  VkPipelineStageFlags2 src_stages_ = VK_PIPELINE_STAGE_2_NONE;
  VkAccessFlags2 src_access_ = VK_ACCESS_2_NONE;
  VkPipelineStageFlags2 dst_stages_ = VK_PIPELINE_STAGE_2_NONE;
  VkAccessFlags2 dst_access_ = VK_ACCESS_2_NONE;
  VkImageLayout old_layout_ = VK_IMAGE_LAYOUT_UNDEFINED;
  VkImageLayout new_layout_ = VK_IMAGE_LAYOUT_UNDEFINED;
};

class VulkanBarrierCalculator {
 public:
  static VulkanBarrier Run(VulkanResourceState* state, VulkanResourceAccess next);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_BARRIER_CALCULATOR_H_
