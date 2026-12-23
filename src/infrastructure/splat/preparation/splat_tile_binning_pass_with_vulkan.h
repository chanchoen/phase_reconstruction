#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_BINNING_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_BINNING_PASS_WITH_VULKAN_H_

#include <cstddef>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/splat/preparation/splat_radix_sorter_with_vulkan.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatTileBinningPassWithVulkan {
 public:
  explicit SplatTileBinningPassWithVulkan(vulkan::VulkanDevice& device);
  SplatTileBinningPassWithVulkan(const SplatTileBinningPassWithVulkan&) = delete;
  SplatTileBinningPassWithVulkan& operator=(const SplatTileBinningPassWithVulkan&) = delete;

  void RecordRowCounts(vulkan::VulkanComputeRecording& recording,
                       const vulkan::VulkanBuffer& sorted_splats,
                       const vulkan::VulkanBuffer& row_counts,
                       const VulkanTileParameters& parameters);
  void RecordBandCounts(vulkan::VulkanComputeRecording& recording,
                        const vulkan::VulkanBuffer& sorted_splats,
                        const vulkan::VulkanBuffer& entry_offsets,
                        const VulkanTileParameters& parameters);
  void RecordTileEntries(vulkan::VulkanComputeRecording& recording,
                         const vulkan::VulkanBuffer& sorted_splats,
                         const vulkan::VulkanBuffer& entry_offsets,
                         const SplatSortEntryBuffers& entry_buffers,
                         const VulkanTileParameters& parameters);
  void RecordTileEntrySplats(vulkan::VulkanComputeRecording& recording,
                             const SplatSortEntryBuffers& entry_buffers, int result_buffer,
                             const VulkanTileParameters& parameters);
  void RecordTileOffsets(vulkan::VulkanComputeRecording& recording,
                         const SplatSortEntryBuffers& entry_buffers, int result_buffer,
                         const vulkan::VulkanBuffer& tile_offsets,
                         const VulkanTileParameters& parameters, std::size_t tile_count);

 private:
  static constexpr vulkan::VulkanResourceAccess kRead_ = vulkan::VulkanResourceAccess::kComputeRead;
  static constexpr vulkan::VulkanResourceAccess kWrite_ =
      vulkan::VulkanResourceAccess::kComputeWrite;
  static constexpr vulkan::VulkanResourceAccess kReadWrite_ =
      vulkan::VulkanResourceAccess::kComputeReadWrite;

  vulkan::VulkanDevice& device_;
  vulkan::VulkanComputeKernel tile_entries_;
  vulkan::VulkanComputeKernel tile_entry_splats_;
  vulkan::VulkanComputeKernel tile_row_counts_;
  vulkan::VulkanComputeKernel band_counts_;
  vulkan::VulkanComputeKernel tile_offsets_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_TILE_BINNING_PASS_WITH_VULKAN_H_
