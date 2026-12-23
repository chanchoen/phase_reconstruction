#ifndef INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_MEMORY_BUDGET_CALCULATOR_H_
#define INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_MEMORY_BUDGET_CALCULATOR_H_

#include <cstddef>
#include <vector>

namespace phase::infrastructure::vulkan {

class VulkanMemoryHeapUsage {
 public:
  std::size_t size_bytes() const;
  void set_size_bytes(std::size_t size_bytes);
  std::size_t usage_bytes() const;
  void set_usage_bytes(std::size_t usage_bytes);
  std::size_t budget_bytes() const;
  void set_budget_bytes(std::size_t budget_bytes);
  bool is_device_local() const;
  void set_is_device_local(bool is_device_local);

 private:
  std::size_t size_bytes_ = 0;
  std::size_t usage_bytes_ = 0;
  std::size_t budget_bytes_ = 0;
  bool is_device_local_ = false;
};

class VulkanMemoryBudget {
 public:
  std::size_t available_bytes() const;
  std::size_t usage_bytes() const;
  void set_usage_bytes(std::size_t usage_bytes);
  std::size_t budget_bytes() const;
  void set_budget_bytes(std::size_t budget_bytes);

 private:
  std::size_t usage_bytes_ = 0;
  std::size_t budget_bytes_ = 0;
};

class VulkanMemoryBudgetCalculator {
 public:
  static VulkanMemoryBudget DiscreteBudget(const std::vector<VulkanMemoryHeapUsage>& heaps);
  static VulkanMemoryBudget UnifiedBudget(const std::vector<VulkanMemoryHeapUsage>& heaps);

  static constexpr std::size_t kSmallDeviceHeapBytes_ = std::size_t{1} << 30;

 private:
  static bool HasLargeDeviceHeap(const std::vector<VulkanMemoryHeapUsage>& heaps);
  static bool IsCounted(const VulkanMemoryHeapUsage& heap, bool has_large_device_heap);
  static void AddHeap(const VulkanMemoryHeapUsage& heap, VulkanMemoryBudget* budget);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_MEMORY_VULKAN_MEMORY_BUDGET_CALCULATOR_H_
