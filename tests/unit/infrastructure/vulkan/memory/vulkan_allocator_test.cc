#include "infrastructure/vulkan/memory/vulkan_allocator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_memory_budget_calculator.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static std::size_t TotalUsage(const std::vector<VulkanMemoryHeapUsage>& heaps) {
  std::size_t total = 0;
  for (const auto& heap : heaps) {
    total += heap.usage_bytes();
  }
  return total;
}

TEST(VulkanAllocator, ReportsEveryMemoryHeapOfTheDevice) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanAllocator& allocator = device->allocator();
  EXPECT_NE(allocator.handle(), nullptr);
  EXPECT_EQ(&allocator.handles(), &device->handles());
  const VkPhysicalDeviceMemoryProperties& properties = device->handles().memory_properties();
  const std::vector<VulkanMemoryHeapUsage> heaps = allocator.HeapUsages();
  ASSERT_EQ(heaps.size(), properties.memoryHeapCount);
  bool has_device_local_heap = false;
  for (std::uint32_t heap = 0; heap < properties.memoryHeapCount; ++heap) {
    EXPECT_EQ(heaps[heap].size_bytes(),
              static_cast<std::size_t>(properties.memoryHeaps[heap].size));
    EXPECT_EQ(heaps[heap].is_device_local(),
              (properties.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0);
    has_device_local_heap = has_device_local_heap || heaps[heap].is_device_local();
  }
  EXPECT_TRUE(has_device_local_heap);
  const VulkanMemoryBudget budget = allocator.DeviceLocalBudget();
  const VulkanMemoryBudget expected =
      device->handles().is_unified_memory()
          ? VulkanMemoryBudgetCalculator::UnifiedBudget(allocator.HeapUsages())
          : VulkanMemoryBudgetCalculator::DiscreteBudget(allocator.HeapUsages());
  EXPECT_EQ(budget.budget_bytes(), expected.budget_bytes());
  EXPECT_GT(budget.budget_bytes(), 0u);
}

TEST(VulkanAllocator, CountsItsOwnAllocationsInTheHeapUsage) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  constexpr VkDeviceSize kByteCount = VkDeviceSize{4} << 20;
  const VulkanAllocator allocator(*context);
  const std::size_t before = TotalUsage(allocator.HeapUsages());
  const VulkanBuffer buffer(allocator, kByteCount, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                            VulkanMemoryKind::kDeviceLocal);
  ASSERT_TRUE(buffer.is_valid());
  EXPECT_GE(TotalUsage(allocator.HeapUsages()), before + kByteCount);
  EXPECT_EQ(context->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*context);
}

}  // namespace phase::infrastructure::vulkan
