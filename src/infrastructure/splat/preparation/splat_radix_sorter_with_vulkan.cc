#include "infrastructure/splat/preparation/splat_radix_sorter_with_vulkan.h"

#include <algorithm>
#include <stdexcept>

#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"

namespace phase::infrastructure::splat {

SplatRadixSorterWithVulkan::SplatRadixSorterWithVulkan(vulkan::VulkanDevice& device)
    : scan_reduce_(device, SplatPreparationKernels::GroupDescription(
                               "scan_reduce_blocks", SplatPreparationKernels::ScanReduceBlocks(),
                               {0, 2}, sizeof(VulkanScanParameters))),
      scan_(device, SplatPreparationKernels::GroupDescription(
                        "scan_blocks", SplatPreparationKernels::ScanBlocks(), {0, 2, 3},
                        sizeof(VulkanScanParameters))),
      histogram_(device, SplatPreparationKernels::GroupDescription(
                             "radix_histogram", SplatPreparationKernels::RadixHistogram(),
                             {0, 2, 3}, sizeof(VulkanRadixParameters))),
      scatter_(device, SplatPreparationKernels::GroupDescription(
                           "radix_scatter", SplatPreparationKernels::RadixScatter(),
                           {0, 1, 3, 4, 5, 6}, sizeof(VulkanRadixParameters))),
      max_group_count_(device.handles().limits().maxComputeWorkGroupCount[0]) {}

void SplatRadixSorterWithVulkan::RequireDispatchableGroups(std::uint32_t group_count) const {
  if (group_count > max_group_count_) {
    throw std::invalid_argument(
        "The splat sort needs more workgroups than one Vulkan dispatch allows.");
  }
}

void SplatRadixSorterWithVulkan::ReserveEntryBuffers(SplatPreparationResourcesWithVulkan& resources,
                                                     std::size_t pair_count) {
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::size_t histogram_count =
      SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(pair_count);
  const std::size_t bytes = pair_count * sizeof(std::uint32_t);
  entry_buffers_.keys()[0] = &resources.Buffer(Resources::kKeys0, bytes);
  entry_buffers_.keys()[1] = &resources.Buffer(Resources::kKeys1, bytes);
  entry_buffers_.values()[0] = &resources.Buffer(Resources::kValues0, bytes);
  entry_buffers_.values()[1] = &resources.Buffer(Resources::kValues1, bytes);
  entry_buffers_.set_entry_slots(&resources.Buffer(Resources::kEntrySlots, bytes));
  entry_buffers_.set_tile_splats(&resources.Buffer(Resources::kTileSplats, bytes));
  entry_buffers_.set_histogram_counts(
      &resources.Buffer(Resources::kHistogram, histogram_count * sizeof(std::uint32_t)));
  entry_buffers_.set_device_counts(
      &resources.Buffer(Resources::kDeviceCounts, SplatPreparationKernels::kDeviceCountBytes_));
}

void SplatRadixSorterWithVulkan::ReserveScanLevels(SplatPreparationResourcesWithVulkan& resources,
                                                   std::size_t max_count) {
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::size_t block = SplatPreparationKernels::kBlockSize_;
  std::size_t level = 0;
  std::size_t count = max_count;
  while (count > block) {
    if (level >= Resources::kScanLevelCount_) {
      throw std::invalid_argument("The splat preparation scan is deeper than its reserved levels.");
    }
    const std::size_t block_count =
        SplatPreparationDispatchCalculator::CalculateBlockCount(count, block);
    scan_levels_[level] =
        &resources.Buffer(static_cast<Resources::Slot>(Resources::kScanLevel0 + level),
                          block_count * sizeof(std::uint32_t));
    count = block_count;
    ++level;
  }
}

void SplatRadixSorterWithVulkan::ForgetBuffers() {
  entry_buffers_ = SplatSortEntryBuffers{};
  scan_levels_.fill(nullptr);
}

void SplatRadixSorterWithVulkan::RecordExclusiveScan(vulkan::VulkanComputeRecording& recording,
                                                     const vulkan::VulkanBuffer& scanned,
                                                     std::uint32_t count) {
  RecordExclusiveScanLevel(recording, scanned, count, 0);
}

void SplatRadixSorterWithVulkan::RecordExclusiveScanLevel(vulkan::VulkanComputeRecording& recording,
                                                          const vulkan::VulkanBuffer& scanned,
                                                          std::uint32_t count, std::size_t level) {
  if (count == 0) {
    return;
  }
  const std::size_t block_count = SplatPreparationDispatchCalculator::CalculateBlockCount(
      count, SplatPreparationKernels::kBlockSize_);
  VulkanScanParameters parameters{count, 0};
  if (block_count == 1) {
    recording.Dispatch(scan_, {{&scanned, kRead_}, {&scanned, kRead_}, {&scanned, kWrite_}},
                       &parameters, sizeof(parameters), 1);
    return;
  }
  if (level >= SplatPreparationResourcesWithVulkan::kScanLevelCount_ ||
      scan_levels_[level] == nullptr) {
    throw std::logic_error("The splat preparation scan levels were not reserved.");
  }
  const vulkan::VulkanBuffer& level_buffer = *scan_levels_[level];
  const std::uint32_t block_groups =
      SplatPreparationDispatchCalculator::CalculateBlockGroups(block_count);
  RequireDispatchableGroups(block_groups);
  recording.Dispatch(scan_reduce_, {{&scanned, kRead_}, {&level_buffer, kWrite_}}, &parameters,
                     sizeof(parameters), block_groups);
  RecordExclusiveScanLevel(recording, level_buffer, static_cast<std::uint32_t>(block_count),
                           level + 1);
  parameters.has_block_offsets = 1;
  recording.Dispatch(scan_, {{&scanned, kRead_}, {&level_buffer, kRead_}, {&scanned, kWrite_}},
                     &parameters, sizeof(parameters), block_groups);
}

int SplatRadixSorterWithVulkan::RecordRadixSort(vulkan::VulkanComputeRecording& recording,
                                                std::uint32_t count, int bit_count,
                                                std::uint32_t count_slot) {
  int source = 0;
  if (count <= 1) {
    return source;
  }
  const std::size_t block_count = SplatPreparationDispatchCalculator::CalculateBlockCount(
      count, SplatPreparationKernels::kBlockSize_);
  for (int shift = 0; shift < bit_count;
       shift += static_cast<int>(SplatPreparationKernels::kRadixBits_)) {
    const VulkanRadixParameters parameters{count, static_cast<std::uint32_t>(shift),
                                           static_cast<std::uint32_t>(block_count), count_slot};
    RecordRadixPass(recording, parameters, source);
    source = 1 - source;
  }
  return source;
}

void SplatRadixSorterWithVulkan::RecordRadixPass(vulkan::VulkanComputeRecording& recording,
                                                 const VulkanRadixParameters& parameters,
                                                 int source) {
  const std::uint32_t block_groups =
      SplatPreparationDispatchCalculator::CalculateBlockGroups(parameters.block_count);
  RequireDispatchableGroups(block_groups);
  const SplatSortEntryBuffers& buffers = entry_buffers_;
  recording.Dispatch(histogram_,
                     {{buffers.keys()[source], kRead_},
                      {buffers.histogram_counts(), kWrite_},
                      {buffers.device_counts(), kRead_}},
                     &parameters, sizeof(parameters), block_groups);
  RecordExclusiveScan(recording, *buffers.histogram_counts(),
                      parameters.block_count * SplatPreparationKernels::kRadixBinCount_);
  recording.Dispatch(scatter_,
                     {{buffers.keys()[source], kRead_},
                      {buffers.values()[source], kRead_},
                      {buffers.histogram_counts(), kRead_},
                      {buffers.keys()[1 - source], kWrite_},
                      {buffers.values()[1 - source], kWrite_},
                      {buffers.device_counts(), kRead_}},
                     &parameters, sizeof(parameters), block_groups);
}

const std::array<const vulkan::VulkanBuffer*, 2>& SplatSortEntryBuffers::keys() const {
  return keys_;
}

std::array<const vulkan::VulkanBuffer*, 2>& SplatSortEntryBuffers::keys() {
  return keys_;
}

void SplatSortEntryBuffers::set_keys(const std::array<const vulkan::VulkanBuffer*, 2>& keys) {
  keys_ = keys;
}

const std::array<const vulkan::VulkanBuffer*, 2>& SplatSortEntryBuffers::values() const {
  return values_;
}

std::array<const vulkan::VulkanBuffer*, 2>& SplatSortEntryBuffers::values() {
  return values_;
}

void SplatSortEntryBuffers::set_values(const std::array<const vulkan::VulkanBuffer*, 2>& values) {
  values_ = values;
}

const vulkan::VulkanBuffer* SplatSortEntryBuffers::entry_slots() const {
  return entry_slots_;
}

void SplatSortEntryBuffers::set_entry_slots(const vulkan::VulkanBuffer* entry_slots) {
  entry_slots_ = entry_slots;
}

const vulkan::VulkanBuffer* SplatSortEntryBuffers::tile_splats() const {
  return tile_splats_;
}

void SplatSortEntryBuffers::set_tile_splats(const vulkan::VulkanBuffer* tile_splats) {
  tile_splats_ = tile_splats;
}

const vulkan::VulkanBuffer* SplatSortEntryBuffers::histogram_counts() const {
  return histogram_counts_;
}

void SplatSortEntryBuffers::set_histogram_counts(const vulkan::VulkanBuffer* histogram_counts) {
  histogram_counts_ = histogram_counts;
}

const vulkan::VulkanBuffer* SplatSortEntryBuffers::device_counts() const {
  return device_counts_;
}

void SplatSortEntryBuffers::set_device_counts(const vulkan::VulkanBuffer* device_counts) {
  device_counts_ = device_counts;
}

const SplatSortEntryBuffers& SplatRadixSorterWithVulkan::entry_buffers() const {
  return entry_buffers_;
}

}  // namespace phase::infrastructure::splat
