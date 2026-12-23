#include "infrastructure/vulkan/memory/vulkan_allocator.h"

#define VMA_IMPLEMENTATION
#include "wrapped_external/vma_include.h"

#include "infrastructure/vulkan/device/vulkan_device_context.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

VulkanAllocator::VulkanAllocator(const VulkanDeviceContext& context) : handles_(context.handles()) {
  VmaVulkanFunctions functions{};
  functions.vkGetInstanceProcAddr = handles_.global_functions().vkGetInstanceProcAddr;
  functions.vkGetDeviceProcAddr = handles_.instance_functions().vkGetDeviceProcAddr;
  VmaAllocatorCreateInfo info{};
  info.vulkanApiVersion = VK_API_VERSION_1_3;
  info.physicalDevice = handles_.physical_device();
  info.device = handles_.device();
  info.instance = handles_.instance();
  info.pVulkanFunctions = &functions;
  if (handles_.has_memory_budget()) {
    info.flags |= VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
  }
  if (handles_.has_memory_priority()) {
    info.flags |= VMA_ALLOCATOR_CREATE_EXT_MEMORY_PRIORITY_BIT;
  }
  VulkanResultValidator::Run(vmaCreateAllocator(&info, &allocator_), "vmaCreateAllocator");
}

VulkanAllocator::~VulkanAllocator() {
  if (allocator_ != nullptr) {
    vmaDestroyAllocator(allocator_);
  }
}

std::vector<VulkanMemoryHeapUsage> VulkanAllocator::HeapUsages() const {
  const VkPhysicalDeviceMemoryProperties& properties = handles_.memory_properties();
  std::vector<VmaBudget> budgets(properties.memoryHeapCount);
  vmaGetHeapBudgets(allocator_, budgets.data());
  std::vector<VulkanMemoryHeapUsage> heaps(properties.memoryHeapCount);
  for (std::uint32_t heap = 0; heap < properties.memoryHeapCount; ++heap) {
    heaps[heap].set_size_bytes(static_cast<std::size_t>(properties.memoryHeaps[heap].size));
    heaps[heap].set_usage_bytes(static_cast<std::size_t>(budgets[heap].usage));
    heaps[heap].set_budget_bytes(static_cast<std::size_t>(budgets[heap].budget));
    heaps[heap].set_is_device_local(
        (properties.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0);
  }
  return heaps;
}

VulkanMemoryBudget VulkanAllocator::DeviceLocalBudget() const {
  const std::vector<VulkanMemoryHeapUsage> heaps = HeapUsages();
  return handles_.is_unified_memory() ? VulkanMemoryBudgetCalculator::UnifiedBudget(heaps)
                                      : VulkanMemoryBudgetCalculator::DiscreteBudget(heaps);
}

VmaAllocator_T* VulkanAllocator::handle() const {
  return allocator_;
}

const VulkanDeviceHandles& VulkanAllocator::handles() const {
  return handles_;
}

}  // namespace phase::infrastructure::vulkan
