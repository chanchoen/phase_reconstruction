#include "infrastructure/vulkan/pipeline/vulkan_graphics_pipeline_description.h"

namespace phase::infrastructure::vulkan {

const VulkanSpirv& VulkanGraphicsPipelineDescription::vertex() const {
  return vertex_;
}

VulkanSpirv& VulkanGraphicsPipelineDescription::vertex() {
  return vertex_;
}

void VulkanGraphicsPipelineDescription::set_vertex(const VulkanSpirv& vertex) {
  vertex_ = vertex;
}

const VulkanSpirv& VulkanGraphicsPipelineDescription::fragment() const {
  return fragment_;
}

VulkanSpirv& VulkanGraphicsPipelineDescription::fragment() {
  return fragment_;
}

void VulkanGraphicsPipelineDescription::set_fragment(const VulkanSpirv& fragment) {
  fragment_ = fragment;
}

const std::vector<VkFormat>& VulkanGraphicsPipelineDescription::color_formats() const {
  return color_formats_;
}

std::vector<VkFormat>& VulkanGraphicsPipelineDescription::color_formats() {
  return color_formats_;
}

void VulkanGraphicsPipelineDescription::set_color_formats(
    const std::vector<VkFormat>& color_formats) {
  color_formats_ = color_formats;
}

VkFormat VulkanGraphicsPipelineDescription::depth_format() const {
  return depth_format_;
}

void VulkanGraphicsPipelineDescription::set_depth_format(VkFormat depth_format) {
  depth_format_ = depth_format;
}

VkSampleCountFlagBits VulkanGraphicsPipelineDescription::samples() const {
  return samples_;
}

void VulkanGraphicsPipelineDescription::set_samples(VkSampleCountFlagBits samples) {
  samples_ = samples;
}

VkPrimitiveTopology VulkanGraphicsPipelineDescription::topology() const {
  return topology_;
}

void VulkanGraphicsPipelineDescription::set_topology(VkPrimitiveTopology topology) {
  topology_ = topology;
}

VkCullModeFlags VulkanGraphicsPipelineDescription::cull_mode() const {
  return cull_mode_;
}

void VulkanGraphicsPipelineDescription::set_cull_mode(VkCullModeFlags cull_mode) {
  cull_mode_ = cull_mode;
}

VkFrontFace VulkanGraphicsPipelineDescription::front_face() const {
  return front_face_;
}

void VulkanGraphicsPipelineDescription::set_front_face(VkFrontFace front_face) {
  front_face_ = front_face;
}

bool VulkanGraphicsPipelineDescription::depth_test() const {
  return depth_test_;
}

void VulkanGraphicsPipelineDescription::set_depth_test(bool depth_test) {
  depth_test_ = depth_test;
}

bool VulkanGraphicsPipelineDescription::depth_write() const {
  return depth_write_;
}

void VulkanGraphicsPipelineDescription::set_depth_write(bool depth_write) {
  depth_write_ = depth_write;
}

VkCompareOp VulkanGraphicsPipelineDescription::depth_compare() const {
  return depth_compare_;
}

void VulkanGraphicsPipelineDescription::set_depth_compare(VkCompareOp depth_compare) {
  depth_compare_ = depth_compare;
}

VulkanBlendMode VulkanGraphicsPipelineDescription::blend() const {
  return blend_;
}

void VulkanGraphicsPipelineDescription::set_blend(VulkanBlendMode blend) {
  blend_ = blend;
}

const std::vector<VkVertexInputBindingDescription>&
VulkanGraphicsPipelineDescription::vertex_bindings() const {
  return vertex_bindings_;
}

std::vector<VkVertexInputBindingDescription>& VulkanGraphicsPipelineDescription::vertex_bindings() {
  return vertex_bindings_;
}

void VulkanGraphicsPipelineDescription::set_vertex_bindings(
    const std::vector<VkVertexInputBindingDescription>& vertex_bindings) {
  vertex_bindings_ = vertex_bindings;
}

const std::vector<VkVertexInputAttributeDescription>&
VulkanGraphicsPipelineDescription::vertex_attributes() const {
  return vertex_attributes_;
}

std::vector<VkVertexInputAttributeDescription>&
VulkanGraphicsPipelineDescription::vertex_attributes() {
  return vertex_attributes_;
}

void VulkanGraphicsPipelineDescription::set_vertex_attributes(
    const std::vector<VkVertexInputAttributeDescription>& vertex_attributes) {
  vertex_attributes_ = vertex_attributes;
}

}  // namespace phase::infrastructure::vulkan
