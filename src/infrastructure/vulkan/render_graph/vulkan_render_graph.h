#ifndef INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_RENDER_GRAPH_H_
#define INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_RENDER_GRAPH_H_

#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/render_graph/vulkan_barrier_calculator.h"

namespace phase::infrastructure::vulkan {

using VulkanRenderGraphResourceId = std::size_t;

class VulkanResourceUse {
 public:
  VulkanResourceUse() = default;
  VulkanResourceUse(VulkanRenderGraphResourceId resource,
                    VulkanResourceAccess access = VulkanResourceAccess::kNone);
  VulkanRenderGraphResourceId resource() const;
  VulkanResourceAccess access() const;

 private:
  VulkanRenderGraphResourceId resource_ = 0;
  VulkanResourceAccess access_ = VulkanResourceAccess::kNone;
};

class VulkanRenderGraph {
 public:
  using Record = std::function<void(VkCommandBuffer)>;

  enum class Start { kAfterEarlierSubmissions, kWithinARecording };

  explicit VulkanRenderGraph(const VulkanDeviceHandles& handles,
                             Start start = Start::kAfterEarlierSubmissions);

  VulkanRenderGraphResourceId ImportBuffer(VkBuffer buffer);
  VulkanRenderGraphResourceId ImportImage(VkImage image, VkImageAspectFlags aspect,
                                          VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED,
                                          bool is_external = false);

  void AddPass(std::string name, std::vector<VulkanResourceUse> uses, Record record);
  void Transition(VulkanRenderGraphResourceId resource, VulkanResourceAccess access);

  void Execute(VkCommandBuffer command_buffer);

  std::size_t pass_count() const;
  std::size_t emitted_barrier_count() const;

 private:
  struct Resource {
    bool is_image = false;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkImage image = VK_NULL_HANDLE;
    VkImageAspectFlags aspect = 0;
    bool is_external = false;
    bool is_acquired = false;
    VulkanResourceState state;
  };
  struct Pass {
    std::string name;
    std::vector<VulkanResourceUse> uses;
    Record record;
  };

  VulkanResourceState InitialState(bool is_image, VkImageLayout layout) const;
  void EmitBarriers(VkCommandBuffer command_buffer, const std::vector<VulkanResourceUse>& uses);

  const VulkanDeviceHandles& handles_;
  Start start_;
  std::vector<Resource> resources_;
  std::vector<Pass> passes_;
  std::size_t emitted_barrier_count_ = 0;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_RENDER_GRAPH_VULKAN_RENDER_GRAPH_H_
