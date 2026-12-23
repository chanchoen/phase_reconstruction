#include "infrastructure/vulkan/render_graph/vulkan_barrier_calculator.h"

#include <stdexcept>

namespace phase::infrastructure::vulkan {

VulkanBarrier VulkanBarrierCalculator::Run(VulkanResourceState* state, VulkanResourceAccess next) {
  if (state == nullptr) {
    throw std::invalid_argument("A barrier needs the resource state.");
  }
  const VulkanAccessScope scope = VulkanResourceAccessConverter::Run(next);
  VulkanBarrier barrier;
  barrier.set_dst_stages(scope.stages());
  barrier.set_dst_access(scope.access());
  barrier.set_old_layout(state->layout());
  barrier.set_new_layout(state->layout());

  const bool needs_layout_change = state->is_image() &&
                                   scope.layout() != VK_IMAGE_LAYOUT_UNDEFINED &&
                                   scope.layout() != state->layout();
  if (needs_layout_change) {
    barrier.set_new_layout(scope.layout());
  }
  const bool write_hazard = scope.writes() && (state->has_unsynchronized_write() ||
                                               state->read_stages() != VK_PIPELINE_STAGE_2_NONE ||
                                               state->write_stages() != VK_PIPELINE_STAGE_2_NONE);
  const bool read_after_write = !scope.writes() &&
                                (state->has_unsynchronized_write() || state->write_stages() != 0) &&
                                ((scope.stages() & ~state->visible_stages()) != 0 ||
                                 (scope.access() & ~state->visible_access()) != 0);

  if (needs_layout_change || write_hazard) {
    barrier.set_is_needed(true);
    barrier.set_src_stages(state->write_stages() | state->read_stages());
    barrier.set_src_access(state->write_access());
  } else if (read_after_write) {
    barrier.set_is_needed(true);
    barrier.set_src_stages(state->write_stages());
    barrier.set_src_access(state->write_access());
  }
  if (barrier.is_needed() && barrier.src_stages() == VK_PIPELINE_STAGE_2_NONE) {
    barrier.set_src_access(VK_ACCESS_2_NONE);
  }
  if (barrier.is_needed() && !needs_layout_change &&
      barrier.src_stages() == VK_PIPELINE_STAGE_2_NONE) {
    barrier.set_is_needed(false);
  }

  if (scope.writes() || needs_layout_change) {
    state->set_has_unsynchronized_write(scope.writes());
    state->set_write_stages(scope.stages());
    state->set_write_access(scope.writes()
                                ? scope.access() &
                                      (VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT |
                                       VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
                                       VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
                                       VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_HOST_WRITE_BIT)
                                : VK_ACCESS_2_NONE);
    state->set_read_stages(VK_PIPELINE_STAGE_2_NONE);
    state->set_visible_stages(scope.writes() ? VK_PIPELINE_STAGE_2_NONE : scope.stages());
    state->set_visible_access(scope.writes() ? VK_ACCESS_2_NONE : scope.access());
    if (!scope.writes()) {
      state->set_read_stages(scope.stages());
    }
  } else {
    state->set_read_stages(state->read_stages() | scope.stages());
    if (barrier.is_needed()) {
      state->set_visible_stages(state->visible_stages() | scope.stages());
      state->set_visible_access(state->visible_access() | scope.access());
    }
  }
  if (needs_layout_change) {
    state->set_layout(scope.layout());
  }
  return barrier;
}

bool VulkanBarrier::is_needed() const {
  return is_needed_;
}

void VulkanBarrier::set_is_needed(bool is_needed) {
  is_needed_ = is_needed;
}

VkPipelineStageFlags2 VulkanBarrier::src_stages() const {
  return src_stages_;
}

void VulkanBarrier::set_src_stages(VkPipelineStageFlags2 src_stages) {
  src_stages_ = src_stages;
}

VkAccessFlags2 VulkanBarrier::src_access() const {
  return src_access_;
}

void VulkanBarrier::set_src_access(VkAccessFlags2 src_access) {
  src_access_ = src_access;
}

VkPipelineStageFlags2 VulkanBarrier::dst_stages() const {
  return dst_stages_;
}

void VulkanBarrier::set_dst_stages(VkPipelineStageFlags2 dst_stages) {
  dst_stages_ = dst_stages;
}

VkAccessFlags2 VulkanBarrier::dst_access() const {
  return dst_access_;
}

void VulkanBarrier::set_dst_access(VkAccessFlags2 dst_access) {
  dst_access_ = dst_access;
}

VkImageLayout VulkanBarrier::old_layout() const {
  return old_layout_;
}

void VulkanBarrier::set_old_layout(VkImageLayout old_layout) {
  old_layout_ = old_layout;
}

VkImageLayout VulkanBarrier::new_layout() const {
  return new_layout_;
}

void VulkanBarrier::set_new_layout(VkImageLayout new_layout) {
  new_layout_ = new_layout;
}

bool VulkanResourceState::is_image() const {
  return is_image_;
}

void VulkanResourceState::set_is_image(bool is_image) {
  is_image_ = is_image;
}

VkImageLayout VulkanResourceState::layout() const {
  return layout_;
}

void VulkanResourceState::set_layout(VkImageLayout layout) {
  layout_ = layout;
}

bool VulkanResourceState::has_unsynchronized_write() const {
  return has_unsynchronized_write_;
}

void VulkanResourceState::set_has_unsynchronized_write(bool has_unsynchronized_write) {
  has_unsynchronized_write_ = has_unsynchronized_write;
}

VkPipelineStageFlags2 VulkanResourceState::write_stages() const {
  return write_stages_;
}

void VulkanResourceState::set_write_stages(VkPipelineStageFlags2 write_stages) {
  write_stages_ = write_stages;
}

VkAccessFlags2 VulkanResourceState::write_access() const {
  return write_access_;
}

void VulkanResourceState::set_write_access(VkAccessFlags2 write_access) {
  write_access_ = write_access;
}

VkPipelineStageFlags2 VulkanResourceState::read_stages() const {
  return read_stages_;
}

void VulkanResourceState::set_read_stages(VkPipelineStageFlags2 read_stages) {
  read_stages_ = read_stages;
}

VkPipelineStageFlags2 VulkanResourceState::visible_stages() const {
  return visible_stages_;
}

void VulkanResourceState::set_visible_stages(VkPipelineStageFlags2 visible_stages) {
  visible_stages_ = visible_stages;
}

VkAccessFlags2 VulkanResourceState::visible_access() const {
  return visible_access_;
}

void VulkanResourceState::set_visible_access(VkAccessFlags2 visible_access) {
  visible_access_ = visible_access;
}

}  // namespace phase::infrastructure::vulkan
