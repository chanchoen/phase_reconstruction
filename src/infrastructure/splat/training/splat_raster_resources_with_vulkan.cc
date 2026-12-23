#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

#include "infrastructure/splat/training/splat_raster_kernels.h"

namespace phase::infrastructure::splat {

SplatRasterResourcesWithVulkan::SplatRasterResourcesWithVulkan(vulkan::VulkanDevice& device)
    : buffers_(device.allocator(), Slots(), "splat rasterizer",
               [&device](vulkan::VulkanBuffer&& buffer) { device.Retire(std::move(buffer)); }),
      uploads_(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload),
      frames_(device.queue(), kFramesInFlight_) {}

std::vector<vulkan::VulkanBufferPoolSlot> SplatRasterResourcesWithVulkan::Slots() {
  const VkBufferUsageFlags device = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                    VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                                    VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  std::vector<vulkan::VulkanBufferPoolSlot> slots(kSlotCount,
                                                  {device, vulkan::VulkanMemoryKind::kDeviceLocal});
  for (const Slot slot : {kImageReadback, kContributionDepthReadback, kContributionWeightReadback,
                          kSortedIndexReadback}) {
    slots[slot] = {VK_BUFFER_USAGE_TRANSFER_DST_BIT, vulkan::VulkanMemoryKind::kHostReadback};
  }
  slots[kPoseSums] = {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, vulkan::VulkanMemoryKind::kHostReadback};
  slots[kDispatchArguments] = {
      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
      vulkan::VulkanMemoryKind::kDeviceLocal};
  return slots;
}

SplatRasterCheckpointBuffers SplatRasterResourcesWithVulkan::AcquireCheckpointBuffers(
    const VulkanSplatDeviceFrame& frame) {
  constexpr std::size_t kTilePixels = SplatRasterKernels::kBackwardTilePixels_;
  const std::size_t band_rows =
      static_cast<std::size_t>(std::max(frame.band_row_end() - frame.band_row_begin(), 0));
  const std::size_t band_tiles = band_rows * static_cast<std::size_t>(frame.tile_count_x());
  const std::size_t entries = static_cast<std::size_t>(std::max(frame.tile_entry_count(), 0));
  const std::size_t checkpoint_slots =
      entries / SplatRasterKernels::kBackwardChunk_ + band_tiles + 1;
  if (checkpoint_slots * kTilePixels >
      static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())) {
    throw std::runtime_error("Vulkan backward tile lists exceed the 32-bit checkpoint range.");
  }
  SplatRasterCheckpointBuffers buffers;
  buffers.set_checkpoints(&Buffer(
      kCheckpoints, checkpoint_slots * kTilePixels * kPixelFinalComponents_ * sizeof(float)));
  buffers.set_pixel_finals(&Buffer(
      kPixelFinals,
      std::max<std::size_t>(band_tiles, 1) * kTilePixels * kPixelFinalComponents_ * sizeof(float)));
  buffers.set_pixel_lasts(&Buffer(
      kPixelLasts, std::max<std::size_t>(band_tiles, 1) * kTilePixels * sizeof(std::int32_t)));
  return buffers;
}

void SplatRasterResourcesWithVulkan::ReleaseAll() {
  frames_.WaitAll();
  forward_image_ = nullptr;
  has_forward_checkpoints_ = false;
  buffers_.ReleaseAll();
}

const vulkan::VulkanBuffer* SplatRasterCheckpointBuffers::checkpoints() const {
  return checkpoints_;
}

void SplatRasterCheckpointBuffers::set_checkpoints(const vulkan::VulkanBuffer* checkpoints) {
  checkpoints_ = checkpoints;
}

const vulkan::VulkanBuffer* SplatRasterCheckpointBuffers::pixel_finals() const {
  return pixel_finals_;
}

void SplatRasterCheckpointBuffers::set_pixel_finals(const vulkan::VulkanBuffer* pixel_finals) {
  pixel_finals_ = pixel_finals;
}

const vulkan::VulkanBuffer* SplatRasterCheckpointBuffers::pixel_lasts() const {
  return pixel_lasts_;
}

void SplatRasterCheckpointBuffers::set_pixel_lasts(const vulkan::VulkanBuffer* pixel_lasts) {
  pixel_lasts_ = pixel_lasts;
}

vulkan::VulkanBuffer& SplatRasterResourcesWithVulkan::Buffer(Slot slot, std::size_t bytes) {
  return buffers_.Acquire(slot, bytes);
}

vulkan::VulkanFrameRing& SplatRasterResourcesWithVulkan::frames() {
  return frames_;
}

vulkan::VulkanStagingRing& SplatRasterResourcesWithVulkan::uploads() {
  return uploads_;
}

const vulkan::VulkanBuffer* SplatRasterResourcesWithVulkan::forward_image() const {
  return forward_image_;
}

void SplatRasterResourcesWithVulkan::set_forward_image(const vulkan::VulkanBuffer* image) {
  forward_image_ = image;
}

bool SplatRasterResourcesWithVulkan::has_forward_checkpoints() const {
  return has_forward_checkpoints_;
}

void SplatRasterResourcesWithVulkan::set_has_forward_checkpoints(bool has_checkpoints) {
  has_forward_checkpoints_ = has_checkpoints;
}

}  // namespace phase::infrastructure::splat
