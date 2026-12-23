#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"

#include <utility>

namespace phase::infrastructure::splat {

SplatPreparationResourcesWithVulkan::SplatPreparationResourcesWithVulkan(
    vulkan::VulkanDevice& device)
    : buffers_(device.allocator(), Slots(), "splat preparation",
               [&device](vulkan::VulkanBuffer&& buffer) { device.Retire(std::move(buffer)); }),
      uploads_(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload),
      frames_(device.queue()) {}

std::vector<vulkan::VulkanBufferPoolSlot> SplatPreparationResourcesWithVulkan::Slots() {
  const VkBufferUsageFlags device = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                    VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                                    VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  std::vector<vulkan::VulkanBufferPoolSlot> slots(kSlotCount,
                                                  {device, vulkan::VulkanMemoryKind::kDeviceLocal});
  slots[kParameters] = {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, vulkan::VulkanMemoryKind::kHostUpload};
  slots[kBlockSums] = {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, vulkan::VulkanMemoryKind::kHostReadback};
  slots[kRowCounts] = {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                       vulkan::VulkanMemoryKind::kHostReadback};
  slots[kReadback] = {VK_BUFFER_USAGE_TRANSFER_DST_BIT, vulkan::VulkanMemoryKind::kHostReadback};
  slots[kCountReadback] = {VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                           vulkan::VulkanMemoryKind::kHostReadback};
  return slots;
}

void SplatPreparationResourcesWithVulkan::TrackSubmission(
    std::uint64_t value, std::chrono::steady_clock::time_point start) {
  submission_start_ = start;
  submitted_value_ = value;
}

void SplatPreparationResourcesWithVulkan::WaitForSubmission() {
  const std::uint64_t value = submitted_value_;
  submitted_value_ = 0;
  frames_.Wait(value);
}

double SplatPreparationResourcesWithVulkan::ReclaimSubmission() {
  uploads_.Reclaim(frames_.CompletedValue());
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() -
                                                   submission_start_)
      .count();
}

vulkan::VulkanBuffer& SplatPreparationResourcesWithVulkan::Buffer(Slot slot, std::size_t bytes) {
  return buffers_.Acquire(slot, bytes);
}

void SplatPreparationResourcesWithVulkan::Release(Slot slot) {
  buffers_.Release(slot);
}

std::size_t SplatPreparationResourcesWithVulkan::largest_buffer_bytes(Slot slot) const {
  return buffers_.largest_buffer_bytes(slot);
}

void SplatPreparationResourcesWithVulkan::ReleaseAll() {
  buffers_.ReleaseAll();
}

vulkan::VulkanFrameRing& SplatPreparationResourcesWithVulkan::frames() {
  return frames_;
}

vulkan::VulkanStagingRing& SplatPreparationResourcesWithVulkan::uploads() {
  return uploads_;
}

bool SplatPreparationResourcesWithVulkan::has_submission() const {
  return submitted_value_ != 0;
}

}  // namespace phase::infrastructure::splat
