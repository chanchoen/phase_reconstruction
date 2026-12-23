#include "infrastructure/splat/preparation/splat_tile_binning_pass_with_vulkan.h"

#include <cstdint>

#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"

namespace phase::infrastructure::splat {

SplatTileBinningPassWithVulkan::SplatTileBinningPassWithVulkan(vulkan::VulkanDevice& device)
    : device_(device),
      tile_entries_(device,
                    SplatPreparationKernels::ThreadDescription(
                        "generate_tile_entries", SplatPreparationKernels::GenerateTileEntries(),
                        {0, 1, 3, 4, 5, 6}, sizeof(VulkanTileParameters))),
      tile_entry_splats_(
          device, SplatPreparationKernels::ThreadDescription(
                      "gather_tile_entry_splats", SplatPreparationKernels::GatherTileEntrySplats(),
                      {0, 1, 2, 3}, sizeof(VulkanCountParameters))),
      tile_row_counts_(device,
                       SplatPreparationKernels::ThreadDescription(
                           "count_tile_row_entries", SplatPreparationKernels::CountTileRowEntries(),
                           {0, 2}, sizeof(VulkanTileParameters))),
      band_counts_(device,
                   SplatPreparationKernels::ThreadDescription(
                       "count_band_tile_entries", SplatPreparationKernels::CountBandTileEntries(),
                       {0, 2}, sizeof(VulkanTileParameters))),
      tile_offsets_(device,
                    SplatPreparationKernels::ThreadDescription(
                        "calculate_tile_offsets", SplatPreparationKernels::CalculateTileOffsets(),
                        {0, 2, 3}, sizeof(VulkanTileParameters))) {}

void SplatTileBinningPassWithVulkan::RecordRowCounts(vulkan::VulkanComputeRecording& recording,
                                                     const vulkan::VulkanBuffer& sorted_splats,
                                                     const vulkan::VulkanBuffer& row_counts,
                                                     const VulkanTileParameters& parameters) {
  recording.Dispatch(
      tile_row_counts_, {{&sorted_splats, kRead_}, {&row_counts, kReadWrite_}}, &parameters,
      sizeof(parameters),
      SplatPreparationDispatchCalculator::CalculateThreadGroups(parameters.splat_count));
}

void SplatTileBinningPassWithVulkan::RecordBandCounts(vulkan::VulkanComputeRecording& recording,
                                                      const vulkan::VulkanBuffer& sorted_splats,
                                                      const vulkan::VulkanBuffer& entry_offsets,
                                                      const VulkanTileParameters& parameters) {
  recording.Dispatch(
      band_counts_, {{&sorted_splats, kRead_}, {&entry_offsets, kWrite_}}, &parameters,
      sizeof(parameters),
      SplatPreparationDispatchCalculator::CalculateThreadGroups(parameters.splat_count));
}

void SplatTileBinningPassWithVulkan::RecordTileEntries(vulkan::VulkanComputeRecording& recording,
                                                       const vulkan::VulkanBuffer& sorted_splats,
                                                       const vulkan::VulkanBuffer& entry_offsets,
                                                       const SplatSortEntryBuffers& entry_buffers,
                                                       const VulkanTileParameters& parameters) {
  recording.Dispatch(tile_entries_,
                     {{&sorted_splats, kRead_},
                      {&entry_offsets, kRead_},
                      {entry_buffers.keys()[0], kWrite_},
                      {entry_buffers.values()[0], kWrite_},
                      {entry_buffers.entry_slots(), kWrite_},
                      {entry_buffers.device_counts(), kRead_}},
                     &parameters, sizeof(parameters),
                     SplatPreparationDispatchCalculator::CalculateEntryGroups(
                         parameters.splat_count, device_.handles().subgroup().size()));
}

void SplatTileBinningPassWithVulkan::RecordTileEntrySplats(
    vulkan::VulkanComputeRecording& recording, const SplatSortEntryBuffers& entry_buffers,
    int result_buffer, const VulkanTileParameters& parameters) {
  const std::size_t entry_count = parameters.entry_count;
  if (entry_count == 0) {
    return;
  }
  const VulkanCountParameters constants{parameters.entry_count};
  recording.Dispatch(
      tile_entry_splats_,
      {{entry_buffers.values()[result_buffer], kRead_},
       {entry_buffers.entry_slots(), kRead_},
       {entry_buffers.tile_splats(), kWrite_},
       {entry_buffers.device_counts(), kRead_}},
      &constants, sizeof(constants),
      static_cast<std::uint32_t>(SplatPreparationDispatchCalculator::CalculateBlockCount(
          entry_count, SplatPreparationKernels::kThreadgroupSize_)));
}

void SplatTileBinningPassWithVulkan::RecordTileOffsets(vulkan::VulkanComputeRecording& recording,
                                                       const SplatSortEntryBuffers& entry_buffers,
                                                       int result_buffer,
                                                       const vulkan::VulkanBuffer& tile_offsets,
                                                       const VulkanTileParameters& parameters,
                                                       std::size_t tile_count) {
  recording.Dispatch(tile_offsets_,
                     {{entry_buffers.keys()[result_buffer], kRead_},
                      {&tile_offsets, kWrite_},
                      {entry_buffers.device_counts(), kRead_}},
                     &parameters, sizeof(parameters),
                     SplatPreparationDispatchCalculator::CalculateThreadGroups(tile_count + 1));
}

}  // namespace phase::infrastructure::splat
