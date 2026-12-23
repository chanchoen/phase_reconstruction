#ifndef INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_STAGING_RING_H_
#define INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_STAGING_RING_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/memory/vulkan_allocator.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"

namespace phase::infrastructure::vulkan {

class VulkanStagingAllocation {
 public:
  VkBuffer buffer() const;
  void set_buffer(VkBuffer buffer);
  VkDeviceSize offset() const;
  void set_offset(VkDeviceSize offset);
  std::byte* data() const;
  void set_data(std::byte* data);
  std::size_t byte_count() const;
  void set_byte_count(std::size_t byte_count);

 private:
  VkBuffer buffer_ = VK_NULL_HANDLE;
  VkDeviceSize offset_ = 0;
  std::byte* data_ = nullptr;
  std::size_t byte_count_ = 0;
};

class VulkanStagingRing {
 public:
  static constexpr std::size_t kDefaultChunkBytes_ = std::size_t{16} << 20;
  static constexpr std::size_t kDefaultAlignment_ = 256;
  static constexpr std::size_t kMinStorageAlignment_ = 16;
  static constexpr std::size_t kIdleReclaimCount_ = 64;

  VulkanStagingRing(const VulkanAllocator& allocator, VulkanMemoryKind kind,
                    VkBufferUsageFlags extra_usage = 0,
                    std::size_t chunk_bytes = kDefaultChunkBytes_);

  void Reclaim(std::uint64_t completed_value);
  VulkanStagingAllocation Allocate(std::size_t byte_count, std::uint64_t use_value,
                                   std::size_t alignment = kDefaultAlignment_);
  VulkanStagingAllocation StageStorage(const void* data, std::size_t byte_count,
                                       std::uint64_t use_value);
  void FlushPending();

  std::size_t chunk_count() const;
  std::size_t chunk_bytes() const;
  std::size_t allocated_bytes() const;

 private:
  struct Chunk {
    VulkanBuffer buffer;
    std::size_t used = 0;
    std::size_t flushed = 0;
    std::uint64_t last_use_value = 0;
    bool is_used_since_reclaim = false;
    std::size_t idle_reclaim_count = 0;
  };

  Chunk* FindFittingChunk(std::size_t byte_count, std::size_t alignment, std::size_t* offset);
  void ReleaseIdleOversizedChunks();
  void CountIdleReclaim(Chunk* chunk) const;
  void ReleaseLongIdleChunks();
  Chunk* AppendChunk(std::size_t byte_count);

  const VulkanAllocator& allocator_;
  VulkanMemoryKind kind_;
  VkBufferUsageFlags usage_;
  std::size_t chunk_bytes_;
  std::vector<Chunk> chunks_;
  std::uint64_t completed_value_ = 0;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_STAGING_RING_H_
