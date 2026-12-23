#include "infrastructure/vulkan/render_graph/vulkan_render_graph.h"

#include <stdexcept>

namespace phase::infrastructure::vulkan {

VulkanRenderGraphResourceId VulkanRenderGraph::ImportBuffer(VkBuffer buffer) {
  if (buffer == VK_NULL_HANDLE) {
    throw std::invalid_argument("The pass graph needs a buffer.");
  }
  Resource resource;
  resource.buffer = buffer;
  resource.state = InitialState(false, VK_IMAGE_LAYOUT_UNDEFINED);
  resources_.push_back(resource);
  return resources_.size() - 1;
}

VulkanResourceState VulkanRenderGraph::InitialState(bool is_image, VkImageLayout layout) const {
  VulkanResourceState state;
  state.set_is_image(is_image);
  state.set_layout(layout);
  if (start_ == Start::kAfterEarlierSubmissions) {
    state.set_has_unsynchronized_write(true);
    state.set_write_stages(VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT);
    state.set_write_access(VK_ACCESS_2_MEMORY_WRITE_BIT);
  }
  return state;
}

VulkanRenderGraphResourceId VulkanRenderGraph::ImportImage(VkImage image, VkImageAspectFlags aspect,
                                                           VkImageLayout layout, bool is_external) {
  if (image == VK_NULL_HANDLE) {
    throw std::invalid_argument("The pass graph needs an image.");
  }
  Resource resource;
  resource.is_image = true;
  resource.image = image;
  resource.aspect = aspect;
  resource.is_external = is_external;
  resource.state = InitialState(true, layout);
  resources_.push_back(resource);
  return resources_.size() - 1;
}

void VulkanRenderGraph::AddPass(std::string name, std::vector<VulkanResourceUse> uses,
                                Record record) {
  for (const auto& use : uses) {
    if (use.resource() >= resources_.size()) {
      throw std::out_of_range("The pass uses a resource the graph does not know.");
    }
  }
  passes_.push_back({std::move(name), std::move(uses), std::move(record)});
}

void VulkanRenderGraph::Transition(VulkanRenderGraphResourceId resource,
                                   VulkanResourceAccess access) {
  AddPass("transition", {{resource, access}}, nullptr);
}

void VulkanRenderGraph::Execute(VkCommandBuffer command_buffer) {
  for (auto& pass : passes_) {
    EmitBarriers(command_buffer, pass.uses);
    if (pass.record != nullptr) {
      pass.record(command_buffer);
    }
  }
  passes_.clear();
}

void VulkanRenderGraph::EmitBarriers(VkCommandBuffer command_buffer,
                                     const std::vector<VulkanResourceUse>& uses) {
  std::vector<VkBufferMemoryBarrier2> buffer_barriers;
  std::vector<VkImageMemoryBarrier2> image_barriers;
  for (const auto& use : uses) {
    Resource& resource = resources_[use.resource()];
    const bool releases = use.access() == VulkanResourceAccess::kExternalRelease;
    const bool acquires = resource.is_external && !resource.is_acquired && !releases;
    VulkanBarrier barrier = VulkanBarrierCalculator::Run(&resource.state, use.access());
    if (!barrier.is_needed() && !acquires && !releases) {
      continue;
    }
    if (resource.is_image) {
      VkImageMemoryBarrier2 image_barrier{};
      image_barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
      image_barrier.srcStageMask = barrier.src_stages();
      image_barrier.srcAccessMask = barrier.src_access();
      image_barrier.dstStageMask = barrier.dst_stages();
      image_barrier.dstAccessMask = barrier.dst_access();
      image_barrier.oldLayout = barrier.old_layout();
      image_barrier.newLayout = barrier.new_layout();
      image_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      image_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      if (acquires) {
        image_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
        image_barrier.dstQueueFamilyIndex = handles_.queue_family_index();
        resource.is_acquired = true;
      }
      if (releases) {
        image_barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        image_barrier.dstAccessMask = VK_ACCESS_2_NONE;
        image_barrier.srcQueueFamilyIndex = handles_.queue_family_index();
        image_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
        resource.is_acquired = false;
      }
      image_barrier.image = resource.image;
      image_barrier.subresourceRange = {resource.aspect, 0, VK_REMAINING_MIP_LEVELS, 0,
                                        VK_REMAINING_ARRAY_LAYERS};
      image_barriers.push_back(image_barrier);
    } else {
      VkBufferMemoryBarrier2 buffer_barrier{};
      buffer_barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
      buffer_barrier.srcStageMask = barrier.src_stages();
      buffer_barrier.srcAccessMask = barrier.src_access();
      buffer_barrier.dstStageMask = barrier.dst_stages();
      buffer_barrier.dstAccessMask = barrier.dst_access();
      buffer_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      buffer_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      buffer_barrier.buffer = resource.buffer;
      buffer_barrier.offset = 0;
      buffer_barrier.size = VK_WHOLE_SIZE;
      buffer_barriers.push_back(buffer_barrier);
    }
  }
  if (buffer_barriers.empty() && image_barriers.empty()) {
    return;
  }
  VkDependencyInfo dependency{};
  dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
  dependency.bufferMemoryBarrierCount = static_cast<std::uint32_t>(buffer_barriers.size());
  dependency.pBufferMemoryBarriers = buffer_barriers.data();
  dependency.imageMemoryBarrierCount = static_cast<std::uint32_t>(image_barriers.size());
  dependency.pImageMemoryBarriers = image_barriers.data();
  handles_.functions().vkCmdPipelineBarrier2(command_buffer, &dependency);
  emitted_barrier_count_ += buffer_barriers.size() + image_barriers.size();
}

VulkanResourceUse::VulkanResourceUse(VulkanRenderGraphResourceId resource,
                                     VulkanResourceAccess access)
    : resource_(resource), access_(access) {}

VulkanRenderGraphResourceId VulkanResourceUse::resource() const {
  return resource_;
}

VulkanResourceAccess VulkanResourceUse::access() const {
  return access_;
}

VulkanRenderGraph::VulkanRenderGraph(const VulkanDeviceHandles& handles, Start start)
    : handles_(handles), start_(start) {}

std::size_t VulkanRenderGraph::pass_count() const {
  return passes_.size();
}

std::size_t VulkanRenderGraph::emitted_barrier_count() const {
  return emitted_barrier_count_;
}

}  // namespace phase::infrastructure::vulkan
