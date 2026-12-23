#include "infrastructure/splat/preparation/splat_depth_order_pass_with_vulkan.h"

#include <cstdint>

#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"
#include "infrastructure/splat/preparation/splat_preparation_kernels.h"

namespace phase::infrastructure::splat {

SplatDepthOrderPassWithVulkan::SplatDepthOrderPassWithVulkan(vulkan::VulkanDevice& device)
    : compact_(device,
               SplatPreparationKernels::ThreadDescription(
                   "compact_visible_splats", SplatPreparationKernels::CompactVisibleSplats(),
                   {0, 1, 2, 4, 5}, sizeof(VulkanCountParameters))),
      gather_(device,
              SplatPreparationKernels::ThreadDescription(
                  "gather_sorted_splats", SplatPreparationKernels::GatherSortedSplats(),
                  {0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12}, sizeof(VulkanGatherParameters))) {}

void SplatDepthOrderPassWithVulkan::RecordCompaction(vulkan::VulkanComputeRecording& recording,
                                                     const SplatSortBuffers& buffers,
                                                     const SplatSortEntryBuffers& entry_buffers,
                                                     std::size_t gaussian_count) {
  const VulkanCountParameters parameters{static_cast<std::uint32_t>(gaussian_count)};
  recording.Dispatch(compact_,
                     {{buffers.tile_counts(), kRead_},
                      {buffers.visible_offsets(), kRead_},
                      {buffers.depths(), kRead_},
                      {entry_buffers.keys()[0], kWrite_},
                      {entry_buffers.values()[0], kWrite_}},
                     &parameters, sizeof(parameters),
                     SplatPreparationDispatchCalculator::CalculateThreadGroups(gaussian_count));
}

void SplatDepthOrderPassWithVulkan::RecordGather(vulkan::VulkanComputeRecording& recording,
                                                 const SplatSortBuffers& buffers,
                                                 const vulkan::VulkanBuffer& depth_order,
                                                 std::size_t splat_count) {
  const VulkanGatherParameters parameters{
      static_cast<std::uint32_t>(splat_count),
      buffers.drawn_pages() != nullptr ? buffers.page_capacity() : 0u};
  const vulkan::VulkanBuffer& drawn_pages =
      buffers.drawn_pages() != nullptr ? *buffers.drawn_pages() : depth_order;
  recording.Dispatch(gather_,
                     {{&depth_order, kRead_},
                      {buffers.projected(), kRead_},
                      {buffers.depths(), kRead_},
                      {buffers.compensations(), kRead_},
                      {buffers.sorted_splats(), kWrite_},
                      {buffers.sorted_depths(), kWrite_},
                      {buffers.sorted_indices(), kWrite_},
                      {buffers.sorted_compensations(), kWrite_},
                      {buffers.entry_offsets(), kWrite_},
                      {buffers.tile_counts(), kRead_},
                      {&drawn_pages, kRead_},
                      {buffers.device_counts(), kRead_}},
                     &parameters, sizeof(parameters),
                     SplatPreparationDispatchCalculator::CalculateThreadGroups(splat_count));
}

}  // namespace phase::infrastructure::splat
