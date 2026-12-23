#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEPTH_ORDER_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEPTH_ORDER_PASS_WITH_VULKAN_H_

#include <cstddef>

#include "infrastructure/splat/preparation/splat_radix_sorter_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_sort_buffers.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatDepthOrderPassWithVulkan {
 public:
  explicit SplatDepthOrderPassWithVulkan(vulkan::VulkanDevice& device);
  SplatDepthOrderPassWithVulkan(const SplatDepthOrderPassWithVulkan&) = delete;
  SplatDepthOrderPassWithVulkan& operator=(const SplatDepthOrderPassWithVulkan&) = delete;

  void RecordCompaction(vulkan::VulkanComputeRecording& recording, const SplatSortBuffers& buffers,
                        const SplatSortEntryBuffers& entry_buffers, std::size_t gaussian_count);
  void RecordGather(vulkan::VulkanComputeRecording& recording, const SplatSortBuffers& buffers,
                    const vulkan::VulkanBuffer& depth_order, std::size_t splat_count);

 private:
  static constexpr vulkan::VulkanResourceAccess kRead_ = vulkan::VulkanResourceAccess::kComputeRead;
  static constexpr vulkan::VulkanResourceAccess kWrite_ =
      vulkan::VulkanResourceAccess::kComputeWrite;

  vulkan::VulkanComputeKernel compact_;
  vulkan::VulkanComputeKernel gather_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_DEPTH_ORDER_PASS_WITH_VULKAN_H_
