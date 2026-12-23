#ifndef INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_RESOURCE_ACCESS_CONVERTER_H_
#define INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_RESOURCE_ACCESS_CONVERTER_H_

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

enum class VulkanResourceAccess {
  kNone,
  kComputeRead,
  kComputeWrite,
  kComputeReadWrite,
  kComputeSampled,
  kIndirectRead,
  kVertexRead,
  kIndexRead,
  kGraphicsShaderRead,
  kFragmentSampled,
  kColorAttachmentWrite,
  kColorAttachmentReadWrite,
  kDepthAttachmentWrite,
  kDepthAttachmentReadWrite,
  kDepthSampled,
  kTransferRead,
  kTransferWrite,
  kHostRead,
  kHostWrite,
  kExternalRelease,
  kPresent,
};

class VulkanAccessScope {
 public:
  VulkanAccessScope() = default;
  VulkanAccessScope(VkPipelineStageFlags2 stages, VkAccessFlags2 access = VK_ACCESS_2_NONE,
                    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED, bool writes = false);
  VkPipelineStageFlags2 stages() const;
  VkAccessFlags2 access() const;
  VkImageLayout layout() const;
  bool writes() const;

 private:
  VkPipelineStageFlags2 stages_ = VK_PIPELINE_STAGE_2_NONE;
  VkAccessFlags2 access_ = VK_ACCESS_2_NONE;
  VkImageLayout layout_ = VK_IMAGE_LAYOUT_UNDEFINED;
  bool writes_ = false;
};

class VulkanResourceAccessConverter {
 public:
  static VulkanAccessScope Run(VulkanResourceAccess access);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_RESOURCE_ACCESS_CONVERTER_H_
