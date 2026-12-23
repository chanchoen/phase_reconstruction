#ifndef INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_BUFFER_POOL_H_
#define INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_BUFFER_POOL_H_

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/memory/vulkan_allocator.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"

namespace phase::infrastructure::vulkan {

class VulkanBufferPoolSlot {
 public:
  VulkanBufferPoolSlot() = default;
  VulkanBufferPoolSlot(VkBufferUsageFlags usage,
                       VulkanMemoryKind kind = VulkanMemoryKind::kDeviceLocal,
                       VulkanMemoryPriority priority = VulkanMemoryPriority::kNormal);
  VkBufferUsageFlags usage() const;
  VulkanMemoryKind kind() const;
  VulkanMemoryPriority priority() const;

 private:
  VkBufferUsageFlags usage_ = 0;
  VulkanMemoryKind kind_ = VulkanMemoryKind::kDeviceLocal;
  VulkanMemoryPriority priority_ = VulkanMemoryPriority::kNormal;
};

class VulkanBufferPool {
 public:
  using Retire = std::function<void(VulkanBuffer&&)>;

  VulkanBufferPool(const VulkanAllocator& allocator, std::vector<VulkanBufferPoolSlot> slots,
                   std::string owner_name, Retire retire = nullptr);

  VulkanBuffer& Acquire(std::size_t slot, std::size_t bytes);
  void Release(std::size_t slot);
  void ReleaseAll();

  std::size_t pooled_bytes() const;
  std::size_t allocation_count() const;
  std::size_t largest_buffer_bytes(std::size_t slot) const;

  static std::size_t GrownCapacity(std::size_t requested_bytes, std::size_t current_bytes);

 private:
  static bool ExceedsBudget(std::size_t bytes_wanted, std::size_t others, std::size_t budget_bytes,
                            bool counts_against_budget);
  static constexpr std::size_t kAllocationGranularity_ = 16384;
  static constexpr double kMebibyte_ = 1024.0 * 1024.0;

  [[noreturn]] void ThrowExhausted(std::size_t required_bytes, std::size_t available_bytes,
                                   const char* reason);

  const VulkanAllocator& allocator_;
  std::vector<VulkanBufferPoolSlot> slots_;
  std::vector<VulkanBuffer> buffers_;
  std::string owner_name_;
  Retire retire_;
  std::size_t allocation_count_ = 0;
  static constexpr std::size_t kGrowthDivisor_ = 4;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_BUFFER_POOL_H_
