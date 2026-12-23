#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_GRAPHICS_PIPELINE_DESCRIPTION_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_GRAPHICS_PIPELINE_DESCRIPTION_H_

#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::vulkan {

enum class VulkanBlendMode { kOpaque, kAlpha, kPremultipliedAlpha, kAdditive };

class VulkanGraphicsPipelineDescription {
 public:
  const VulkanSpirv& vertex() const;
  VulkanSpirv& vertex();
  void set_vertex(const VulkanSpirv& vertex);
  const VulkanSpirv& fragment() const;
  VulkanSpirv& fragment();
  void set_fragment(const VulkanSpirv& fragment);
  const std::vector<VkFormat>& color_formats() const;
  std::vector<VkFormat>& color_formats();
  void set_color_formats(const std::vector<VkFormat>& color_formats);
  VkFormat depth_format() const;
  void set_depth_format(VkFormat depth_format);
  VkSampleCountFlagBits samples() const;
  void set_samples(VkSampleCountFlagBits samples);
  VkPrimitiveTopology topology() const;
  void set_topology(VkPrimitiveTopology topology);
  VkCullModeFlags cull_mode() const;
  void set_cull_mode(VkCullModeFlags cull_mode);
  VkFrontFace front_face() const;
  void set_front_face(VkFrontFace front_face);
  bool depth_test() const;
  void set_depth_test(bool depth_test);
  bool depth_write() const;
  void set_depth_write(bool depth_write);
  VkCompareOp depth_compare() const;
  void set_depth_compare(VkCompareOp depth_compare);
  VulkanBlendMode blend() const;
  void set_blend(VulkanBlendMode blend);
  const std::vector<VkVertexInputBindingDescription>& vertex_bindings() const;
  std::vector<VkVertexInputBindingDescription>& vertex_bindings();
  void set_vertex_bindings(const std::vector<VkVertexInputBindingDescription>& vertex_bindings);
  const std::vector<VkVertexInputAttributeDescription>& vertex_attributes() const;
  std::vector<VkVertexInputAttributeDescription>& vertex_attributes();
  void set_vertex_attributes(
      const std::vector<VkVertexInputAttributeDescription>& vertex_attributes);

 private:
  VulkanSpirv vertex_;
  VulkanSpirv fragment_;
  std::vector<VkFormat> color_formats_;
  VkFormat depth_format_ = VK_FORMAT_UNDEFINED;
  VkSampleCountFlagBits samples_ = VK_SAMPLE_COUNT_1_BIT;
  VkPrimitiveTopology topology_ = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkCullModeFlags cull_mode_ = VK_CULL_MODE_NONE;
  VkFrontFace front_face_ = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  bool depth_test_ = true;
  bool depth_write_ = true;
  VkCompareOp depth_compare_ = VK_COMPARE_OP_LESS;
  VulkanBlendMode blend_ = VulkanBlendMode::kOpaque;
  std::vector<VkVertexInputBindingDescription> vertex_bindings_;
  std::vector<VkVertexInputAttributeDescription> vertex_attributes_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_GRAPHICS_PIPELINE_DESCRIPTION_H_
