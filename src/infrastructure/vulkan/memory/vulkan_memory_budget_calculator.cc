#include "infrastructure/vulkan/memory/vulkan_memory_budget_calculator.h"

#include <algorithm>

namespace phase::infrastructure::vulkan {

VulkanMemoryBudget VulkanMemoryBudgetCalculator::DiscreteBudget(
    const std::vector<VulkanMemoryHeapUsage>& heaps) {
  const bool has_large_device_heap = HasLargeDeviceHeap(heaps);
  VulkanMemoryBudget budget;
  for (const auto& heap : heaps) {
    if (IsCounted(heap, has_large_device_heap)) {
      AddHeap(heap, &budget);
    }
  }
  return budget;
}

VulkanMemoryBudget VulkanMemoryBudgetCalculator::UnifiedBudget(
    const std::vector<VulkanMemoryHeapUsage>& heaps) {
  VulkanMemoryBudget budget;
  for (const auto& heap : heaps) {
    AddHeap(heap, &budget);
  }
  return budget;
}

bool VulkanMemoryBudgetCalculator::HasLargeDeviceHeap(
    const std::vector<VulkanMemoryHeapUsage>& heaps) {
  for (const auto& heap : heaps) {
    if (heap.is_device_local() && heap.size_bytes() >= kSmallDeviceHeapBytes_) {
      return true;
    }
  }
  return false;
}

bool VulkanMemoryBudgetCalculator::IsCounted(const VulkanMemoryHeapUsage& heap,
                                             bool has_large_device_heap) {
  if (!heap.is_device_local()) {
    return false;
  }
  return !has_large_device_heap || heap.size_bytes() >= kSmallDeviceHeapBytes_;
}

void VulkanMemoryBudgetCalculator::AddHeap(const VulkanMemoryHeapUsage& heap,
                                           VulkanMemoryBudget* budget) {
  budget->set_usage_bytes(budget->usage_bytes() + heap.usage_bytes());
  budget->set_budget_bytes(budget->budget_bytes() +
                           (std::min(heap.budget_bytes(), heap.size_bytes())));
}

std::size_t VulkanMemoryBudget::usage_bytes() const {
  return usage_bytes_;
}

void VulkanMemoryBudget::set_usage_bytes(std::size_t usage_bytes) {
  usage_bytes_ = usage_bytes;
}

std::size_t VulkanMemoryBudget::budget_bytes() const {
  return budget_bytes_;
}

void VulkanMemoryBudget::set_budget_bytes(std::size_t budget_bytes) {
  budget_bytes_ = budget_bytes;
}

std::size_t VulkanMemoryHeapUsage::size_bytes() const {
  return size_bytes_;
}

void VulkanMemoryHeapUsage::set_size_bytes(std::size_t size_bytes) {
  size_bytes_ = size_bytes;
}

std::size_t VulkanMemoryHeapUsage::usage_bytes() const {
  return usage_bytes_;
}

void VulkanMemoryHeapUsage::set_usage_bytes(std::size_t usage_bytes) {
  usage_bytes_ = usage_bytes;
}

std::size_t VulkanMemoryHeapUsage::budget_bytes() const {
  return budget_bytes_;
}

void VulkanMemoryHeapUsage::set_budget_bytes(std::size_t budget_bytes) {
  budget_bytes_ = budget_bytes;
}

bool VulkanMemoryHeapUsage::is_device_local() const {
  return is_device_local_;
}

void VulkanMemoryHeapUsage::set_is_device_local(bool is_device_local) {
  is_device_local_ = is_device_local;
}

std::size_t VulkanMemoryBudget::available_bytes() const {
  return budget_bytes_ > usage_bytes_ ? budget_bytes_ - usage_bytes_ : 0;
}

}  // namespace phase::infrastructure::vulkan
