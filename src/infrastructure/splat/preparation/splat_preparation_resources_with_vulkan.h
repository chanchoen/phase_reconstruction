#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_RESOURCES_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_RESOURCES_WITH_VULKAN_H_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatPreparationResourcesWithVulkan {
 public:
  static constexpr std::size_t kScanLevelCount_ = 4;

  enum Slot : std::size_t {
    kGaussians,
    kParameters,
    kProjected,
    kDepths,
    kCompensations,
    kTileCounts,
    kVisibleOffsets,
    kBlockSums,
    kKeys0,
    kKeys1,
    kValues0,
    kValues1,
    kHistogram,
    kSortedSplats,
    kSortedDepths,
    kSortedIndices,
    kSortedCompensations,
    kEntryOffsets,
    kEntrySlots,
    kTileSplats,
    kTileOffsets,
    kRowCounts,
    kDrawnPages,
    kDrawnPageFades,
    kEntities,
    kDeviceCounts,
    kCountReadback,
    kScanLevel0,
    kReadback = kScanLevel0 + kScanLevelCount_,
    kSlotCount
  };

  explicit SplatPreparationResourcesWithVulkan(vulkan::VulkanDevice& device);
  SplatPreparationResourcesWithVulkan(const SplatPreparationResourcesWithVulkan&) = delete;
  SplatPreparationResourcesWithVulkan& operator=(const SplatPreparationResourcesWithVulkan&) =
      delete;

  vulkan::VulkanBuffer& Buffer(Slot slot, std::size_t bytes);
  void Release(Slot slot);
  std::size_t largest_buffer_bytes(Slot slot) const;
  void ReleaseAll();

  vulkan::VulkanFrameRing& frames();
  vulkan::VulkanStagingRing& uploads();

  void TrackSubmission(std::uint64_t value, std::chrono::steady_clock::time_point start);
  bool has_submission() const;
  void WaitForSubmission();
  double ReclaimSubmission();

 private:
  static std::vector<vulkan::VulkanBufferPoolSlot> Slots();

  vulkan::VulkanBufferPool buffers_;
  vulkan::VulkanStagingRing uploads_;
  vulkan::VulkanFrameRing frames_;
  std::uint64_t submitted_value_ = 0;
  std::chrono::steady_clock::time_point submission_start_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_RESOURCES_WITH_VULKAN_H_
