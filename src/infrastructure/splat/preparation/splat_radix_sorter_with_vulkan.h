#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_RADIX_SORTER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_RADIX_SORTER_WITH_VULKAN_H_

#include <array>
#include <cstddef>
#include <cstdint>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatSortEntryBuffers {
 public:
  const std::array<const vulkan::VulkanBuffer*, 2>& keys() const;
  std::array<const vulkan::VulkanBuffer*, 2>& keys();
  void set_keys(const std::array<const vulkan::VulkanBuffer*, 2>& keys);
  const std::array<const vulkan::VulkanBuffer*, 2>& values() const;
  std::array<const vulkan::VulkanBuffer*, 2>& values();
  void set_values(const std::array<const vulkan::VulkanBuffer*, 2>& values);
  const vulkan::VulkanBuffer* entry_slots() const;
  void set_entry_slots(const vulkan::VulkanBuffer* entry_slots);
  const vulkan::VulkanBuffer* tile_splats() const;
  void set_tile_splats(const vulkan::VulkanBuffer* tile_splats);
  const vulkan::VulkanBuffer* histogram_counts() const;
  void set_histogram_counts(const vulkan::VulkanBuffer* histogram_counts);
  const vulkan::VulkanBuffer* device_counts() const;
  void set_device_counts(const vulkan::VulkanBuffer* device_counts);

 private:
  std::array<const vulkan::VulkanBuffer*, 2> keys_ = {nullptr, nullptr};
  std::array<const vulkan::VulkanBuffer*, 2> values_ = {nullptr, nullptr};
  const vulkan::VulkanBuffer* entry_slots_ = nullptr;
  const vulkan::VulkanBuffer* tile_splats_ = nullptr;
  const vulkan::VulkanBuffer* histogram_counts_ = nullptr;
  const vulkan::VulkanBuffer* device_counts_ = nullptr;
};

class SplatRadixSorterWithVulkan {
 public:
  explicit SplatRadixSorterWithVulkan(vulkan::VulkanDevice& device);
  SplatRadixSorterWithVulkan(const SplatRadixSorterWithVulkan&) = delete;
  SplatRadixSorterWithVulkan& operator=(const SplatRadixSorterWithVulkan&) = delete;

  void ReserveEntryBuffers(SplatPreparationResourcesWithVulkan& resources, std::size_t pair_count);
  void ReserveScanLevels(SplatPreparationResourcesWithVulkan& resources, std::size_t max_count);
  void ForgetBuffers();

  void RecordExclusiveScan(vulkan::VulkanComputeRecording& recording,
                           const vulkan::VulkanBuffer& scanned, std::uint32_t count);
  int RecordRadixSort(vulkan::VulkanComputeRecording& recording, std::uint32_t count, int bit_count,
                      std::uint32_t count_slot);

  const SplatSortEntryBuffers& entry_buffers() const;

 private:
  static constexpr vulkan::VulkanResourceAccess kRead_ = vulkan::VulkanResourceAccess::kComputeRead;
  static constexpr vulkan::VulkanResourceAccess kWrite_ =
      vulkan::VulkanResourceAccess::kComputeWrite;

  void RecordExclusiveScanLevel(vulkan::VulkanComputeRecording& recording,
                                const vulkan::VulkanBuffer& scanned, std::uint32_t count,
                                std::size_t level);
  void RecordRadixPass(vulkan::VulkanComputeRecording& recording,
                       const VulkanRadixParameters& parameters, int source);
  void RequireDispatchableGroups(std::uint32_t group_count) const;

  vulkan::VulkanComputeKernel scan_reduce_;
  vulkan::VulkanComputeKernel scan_;
  vulkan::VulkanComputeKernel histogram_;
  vulkan::VulkanComputeKernel scatter_;
  std::uint32_t max_group_count_ = 0;
  SplatSortEntryBuffers entry_buffers_;
  std::array<const vulkan::VulkanBuffer*, SplatPreparationResourcesWithVulkan::kScanLevelCount_>
      scan_levels_{};
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_RADIX_SORTER_WITH_VULKAN_H_
