#ifndef INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_BUFFER_H_
#define INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_BUFFER_H_

#include <cstddef>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/memory/vulkan_allocator.h"

struct VmaAllocation_T;
struct VmaAllocationCreateInfo;

namespace phase::infrastructure::vulkan {

class VulkanBuffer {
 public:
  VulkanBuffer() = default;
  VulkanBuffer(const VulkanAllocator& allocator, VkDeviceSize byte_count, VkBufferUsageFlags usage,
               VulkanMemoryKind kind,
               VulkanMemoryPriority priority = VulkanMemoryPriority::kNormal);
  ~VulkanBuffer();

  VulkanBuffer(const VulkanBuffer&) = delete;
  VulkanBuffer& operator=(const VulkanBuffer&) = delete;
  VulkanBuffer(VulkanBuffer&& other) noexcept;
  VulkanBuffer& operator=(VulkanBuffer&& other) noexcept;

  bool is_valid() const;
  VkBuffer buffer() const;
  VkDeviceSize byte_count() const;
  VkBufferUsageFlags usage() const;
  VulkanMemoryKind kind() const;
  bool is_host_visible() const;
  bool is_host_readable() const;
  void* mapped() const;

  void Write(const void* source, std::size_t byte_count, std::size_t offset = 0);
  void Read(void* destination, std::size_t byte_count, std::size_t offset = 0) const;
  void Flush(std::size_t offset, std::size_t byte_count);

 private:
  static constexpr VkDeviceSize kMinimumByteCount_ = 4;

  static constexpr float kEvictablePriority_ = 0.25f;
  static constexpr float kNormalPriority_ = 0.5f;
  static constexpr float kResidentPriority_ = 1.0f;

  static VkBufferUsageFlags CalculateUsage(VkBufferUsageFlags usage, VulkanMemoryKind kind);
  static VmaAllocationCreateInfo CalculateAllocationInfo(const VulkanAllocator& allocator,
                                                         VulkanMemoryKind kind,
                                                         VulkanMemoryPriority priority);
  static float CalculatePriorityValue(VulkanMemoryPriority priority);
  void ReadMemoryProperties();
  void CheckHostRange(std::size_t offset, std::size_t byte_count) const;
  void Release() noexcept;

  const VulkanAllocator* allocator_ = nullptr;
  VmaAllocation_T* allocation_ = nullptr;
  VkBuffer buffer_ = VK_NULL_HANDLE;
  VkDeviceSize byte_count_ = 0;
  VkBufferUsageFlags usage_ = 0;
  VulkanMemoryKind kind_ = VulkanMemoryKind::kDeviceLocal;
  void* mapped_ = nullptr;
  bool is_host_cached_ = false;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_BUFFER_H_
