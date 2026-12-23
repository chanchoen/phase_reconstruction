#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_RESOURCES_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_RESOURCES_WITH_VULKAN_H_

#include <cstddef>
#include <vector>

#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatRasterCheckpointBuffers {
 public:
  const vulkan::VulkanBuffer* checkpoints() const;
  void set_checkpoints(const vulkan::VulkanBuffer* checkpoints);
  const vulkan::VulkanBuffer* pixel_finals() const;
  void set_pixel_finals(const vulkan::VulkanBuffer* pixel_finals);
  const vulkan::VulkanBuffer* pixel_lasts() const;
  void set_pixel_lasts(const vulkan::VulkanBuffer* pixel_lasts);

 private:
  const vulkan::VulkanBuffer* checkpoints_ = nullptr;
  const vulkan::VulkanBuffer* pixel_finals_ = nullptr;
  const vulkan::VulkanBuffer* pixel_lasts_ = nullptr;
};

class SplatRasterResourcesWithVulkan {
 public:
  static constexpr std::size_t kImagePlanes_ = 4;
  static constexpr std::size_t kFramesInFlight_ = 2;

  enum Slot : std::size_t {
    kImage,
    kImageReadback,
    kMeanPixels,
    kSortedSlots,
    kPoseSums,
    kImageGradient,
    kScreenGradients,
    kChunkOffsets,
    kDispatchArguments,
    kCheckpoints,
    kPixelFinals,
    kPixelLasts,
    kTileEntryGradients,
    kTileEntryRemovalCosts,
    kContributionDepth,
    kContributionDepthReadback,
    kLabelSlots,
    kRayFrames,
    kRowLabels,
    kContributionWeights,
    kContributionWeightReadback,
    kSortedIndexReadback,
    kSlotCount
  };

  explicit SplatRasterResourcesWithVulkan(vulkan::VulkanDevice& device);
  SplatRasterResourcesWithVulkan(const SplatRasterResourcesWithVulkan&) = delete;
  SplatRasterResourcesWithVulkan& operator=(const SplatRasterResourcesWithVulkan&) = delete;

  vulkan::VulkanBuffer& Buffer(Slot slot, std::size_t bytes);
  SplatRasterCheckpointBuffers AcquireCheckpointBuffers(const VulkanSplatDeviceFrame& frame);
  void ReleaseAll();

  vulkan::VulkanFrameRing& frames();
  vulkan::VulkanStagingRing& uploads();

  const vulkan::VulkanBuffer* forward_image() const;
  void set_forward_image(const vulkan::VulkanBuffer* image);
  bool has_forward_checkpoints() const;
  void set_has_forward_checkpoints(bool has_checkpoints);

 private:
  static std::vector<vulkan::VulkanBufferPoolSlot> Slots();

  vulkan::VulkanBufferPool buffers_;
  vulkan::VulkanStagingRing uploads_;
  vulkan::VulkanFrameRing frames_;
  const vulkan::VulkanBuffer* forward_image_ = nullptr;
  bool has_forward_checkpoints_ = false;
  static constexpr std::size_t kPixelFinalComponents_ = 4;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_RESOURCES_WITH_VULKAN_H_
