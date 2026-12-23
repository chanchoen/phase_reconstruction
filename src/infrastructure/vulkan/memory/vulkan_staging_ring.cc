#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

VulkanStagingRing::VulkanStagingRing(const VulkanAllocator& allocator, VulkanMemoryKind kind,
                                     VkBufferUsageFlags extra_usage, std::size_t chunk_bytes)
    : allocator_(allocator),
      kind_(kind),
      usage_(extra_usage |
             (kind == VulkanMemoryKind::kHostUpload ? VK_BUFFER_USAGE_TRANSFER_SRC_BIT
                                                    : VK_BUFFER_USAGE_TRANSFER_DST_BIT)),
      chunk_bytes_(chunk_bytes) {
  if (kind == VulkanMemoryKind::kDeviceLocal) {
    throw std::invalid_argument("A staging ring needs host-visible memory.");
  }
  if (chunk_bytes == 0) {
    throw std::invalid_argument("A staging ring needs a positive chunk size.");
  }
}

void VulkanStagingRing::Reclaim(std::uint64_t completed_value) {
  completed_value_ = std::max(completed_value_, completed_value);
  for (auto& chunk : chunks_) {
    if (chunk.last_use_value <= completed_value_) {
      CountIdleReclaim(&chunk);
      chunk.used = 0;
      chunk.flushed = 0;
    }
  }
  ReleaseLongIdleChunks();
}

void VulkanStagingRing::CountIdleReclaim(Chunk* chunk) const {
  chunk->idle_reclaim_count = chunk->is_used_since_reclaim ? 0 : chunk->idle_reclaim_count + 1;
  chunk->is_used_since_reclaim = false;
}

void VulkanStagingRing::ReleaseLongIdleChunks() {
  if (chunks_.size() <= 1) {
    return;
  }
  chunks_.erase(std::remove_if(chunks_.begin() + 1, chunks_.end(),
                               [](const Chunk& chunk) {
                                 return chunk.used == 0 &&
                                        chunk.idle_reclaim_count >= kIdleReclaimCount_;
                               }),
                chunks_.end());
}

VulkanStagingAllocation VulkanStagingRing::Allocate(std::size_t byte_count, std::uint64_t use_value,
                                                    std::size_t alignment) {
  if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
    throw std::invalid_argument("A staging alignment must be a power of two.");
  }
  const std::size_t bytes = std::max<std::size_t>(byte_count, 1);
  std::size_t offset = 0;
  Chunk* target = FindFittingChunk(bytes, alignment, &offset);
  if (target == nullptr) {
    ReleaseIdleOversizedChunks();
    target = AppendChunk(bytes);
    offset = 0;
  }
  target->used = offset + bytes;
  target->last_use_value = std::max(target->last_use_value, use_value);
  target->is_used_since_reclaim = true;
  VulkanStagingAllocation allocation;
  allocation.set_buffer(target->buffer.buffer());
  allocation.set_offset(offset);
  allocation.set_data(static_cast<std::byte*>(target->buffer.mapped()) + offset);
  allocation.set_byte_count(bytes);
  return allocation;
}

VulkanStagingRing::Chunk* VulkanStagingRing::FindFittingChunk(std::size_t byte_count,
                                                              std::size_t alignment,
                                                              std::size_t* offset) {
  for (auto& chunk : chunks_) {
    const std::size_t aligned = (chunk.used + alignment - 1) & ~(alignment - 1);
    if (aligned + byte_count <= chunk.buffer.byte_count()) {
      *offset = aligned;
      return &chunk;
    }
  }
  return nullptr;
}

void VulkanStagingRing::ReleaseIdleOversizedChunks() {
  chunks_.erase(std::remove_if(chunks_.begin(), chunks_.end(),
                               [this](const Chunk& chunk) {
                                 return chunk.used == 0 &&
                                        chunk.last_use_value <= completed_value_ &&
                                        chunk.buffer.byte_count() > chunk_bytes_;
                               }),
                chunks_.end());
}

VulkanStagingRing::Chunk* VulkanStagingRing::AppendChunk(std::size_t byte_count) {
  Chunk chunk;
  chunk.buffer = VulkanBuffer(allocator_, std::max(chunk_bytes_, byte_count), usage_, kind_);
  chunks_.push_back(std::move(chunk));
  return &chunks_.back();
}

std::size_t VulkanStagingRing::allocated_bytes() const {
  std::size_t total = 0;
  for (const auto& chunk : chunks_) {
    total += static_cast<std::size_t>(chunk.buffer.byte_count());
  }
  return total;
}

VulkanStagingAllocation VulkanStagingRing::StageStorage(const void* data, std::size_t byte_count,
                                                        std::uint64_t use_value) {
  const std::size_t alignment = std::max<std::size_t>(
      allocator_.handles().limits().minStorageBufferOffsetAlignment, kMinStorageAlignment_);
  const VulkanStagingAllocation allocation = Allocate(byte_count, use_value, alignment);
  if (byte_count > 0) {
    std::memcpy(allocation.data(), data, byte_count);
  }
  return allocation;
}

void VulkanStagingRing::FlushPending() {
  if (kind_ != VulkanMemoryKind::kHostUpload) {
    return;
  }
  for (auto& chunk : chunks_) {
    if (chunk.used > chunk.flushed) {
      chunk.buffer.Flush(chunk.flushed, chunk.used - chunk.flushed);
      chunk.flushed = chunk.used;
    }
  }
}

VkBuffer VulkanStagingAllocation::buffer() const {
  return buffer_;
}

void VulkanStagingAllocation::set_buffer(VkBuffer buffer) {
  buffer_ = buffer;
}

VkDeviceSize VulkanStagingAllocation::offset() const {
  return offset_;
}

void VulkanStagingAllocation::set_offset(VkDeviceSize offset) {
  offset_ = offset;
}

std::byte* VulkanStagingAllocation::data() const {
  return data_;
}

void VulkanStagingAllocation::set_data(std::byte* data) {
  data_ = data;
}

std::size_t VulkanStagingAllocation::byte_count() const {
  return byte_count_;
}

void VulkanStagingAllocation::set_byte_count(std::size_t byte_count) {
  byte_count_ = byte_count;
}

std::size_t VulkanStagingRing::chunk_count() const {
  return chunks_.size();
}

std::size_t VulkanStagingRing::chunk_bytes() const {
  return chunk_bytes_;
}

}  // namespace phase::infrastructure::vulkan
