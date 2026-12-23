#ifndef INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_ALLOCATOR_H_
#define INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_ALLOCATOR_H_

#include <cstddef>
#include <vector>

#include "infrastructure/vulkan/memory/vulkan_memory_budget_calculator.h"

struct VmaAllocator_T;

namespace phase::infrastructure::vulkan {

class VulkanDeviceContext;
class VulkanDeviceHandles;

enum class VulkanMemoryKind { kDeviceLocal, kHostUpload, kHostReadback };

enum class VulkanMemoryPriority { kEvictable, kNormal, kResident };

class VulkanAllocator {
 public:
  explicit VulkanAllocator(const VulkanDeviceContext& context);
  ~VulkanAllocator();
  VulkanAllocator(const VulkanAllocator&) = delete;
  VulkanAllocator& operator=(const VulkanAllocator&) = delete;

  VmaAllocator_T* handle() const;
  const VulkanDeviceHandles& handles() const;

  std::vector<VulkanMemoryHeapUsage> HeapUsages() const;
  VulkanMemoryBudget DeviceLocalBudget() const;

 private:
  const VulkanDeviceHandles& handles_;
  VmaAllocator_T* allocator_ = nullptr;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_ALLOCATOR_H_
