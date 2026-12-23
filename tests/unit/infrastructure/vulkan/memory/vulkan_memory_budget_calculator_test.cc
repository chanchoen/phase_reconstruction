#include "infrastructure/vulkan/memory/vulkan_memory_budget_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

namespace phase::infrastructure::vulkan {

struct BudgetHeaps {
  static constexpr std::size_t kGibibyte_ = std::size_t{1} << 30;
  static constexpr std::size_t kMebibyte_ = std::size_t{1} << 20;
};

static VulkanMemoryHeapUsage Heap(std::size_t size_bytes, std::size_t usage_bytes,
                                  std::size_t budget_bytes, bool is_device_local) {
  VulkanMemoryHeapUsage heap;
  heap.set_size_bytes(size_bytes);
  heap.set_usage_bytes(usage_bytes);
  heap.set_budget_bytes(budget_bytes);
  heap.set_is_device_local(is_device_local);
  return heap;
}

TEST(VulkanMemoryBudgetCalculatorTest, SumsOnlyDeviceLocalHeapsAndCapsTheBudgetAtTheHeapSize) {
  const std::vector<VulkanMemoryHeapUsage> heaps = {
      Heap(8000, 1000, 7000, true), Heap(16000, 500, 12000, false), Heap(256, 10, 300, true)};
  const VulkanMemoryBudget budget = VulkanMemoryBudgetCalculator::DiscreteBudget(heaps);
  EXPECT_EQ(budget.usage_bytes(), 1010u);
  EXPECT_EQ(budget.budget_bytes(), 7256u);
  EXPECT_EQ(budget.available_bytes(), 6246u);
}

TEST(VulkanMemoryBudgetCalculatorTest, LeavesOutTheSmallBarHeapBesideALargeVideoMemoryHeap) {
  const std::vector<VulkanMemoryHeapUsage> heaps = {
      Heap(8 * BudgetHeaps::kGibibyte_, BudgetHeaps::kGibibyte_, 7 * BudgetHeaps::kGibibyte_, true),
      Heap(32 * BudgetHeaps::kGibibyte_, 0, 16 * BudgetHeaps::kGibibyte_, false),
      Heap(256 * BudgetHeaps::kMebibyte_, 10 * BudgetHeaps::kMebibyte_,
           256 * BudgetHeaps::kMebibyte_, true)};
  const VulkanMemoryBudget budget = VulkanMemoryBudgetCalculator::DiscreteBudget(heaps);
  EXPECT_EQ(budget.usage_bytes(), BudgetHeaps::kGibibyte_);
  EXPECT_EQ(budget.budget_bytes(), 7 * BudgetHeaps::kGibibyte_);
}

TEST(VulkanMemoryBudgetCalculatorTest, UnifiedMemoryCountsEveryHeap) {
  const std::vector<VulkanMemoryHeapUsage> heaps = {
      Heap(512 * BudgetHeaps::kMebibyte_, 100, 512 * BudgetHeaps::kMebibyte_, true),
      Heap(16 * BudgetHeaps::kGibibyte_, 200, 8 * BudgetHeaps::kGibibyte_, false)};
  const VulkanMemoryBudget budget = VulkanMemoryBudgetCalculator::UnifiedBudget(heaps);
  EXPECT_EQ(budget.usage_bytes(), 300u);
  EXPECT_EQ(budget.budget_bytes(), 512 * BudgetHeaps::kMebibyte_ + 8 * BudgetHeaps::kGibibyte_);
}

TEST(VulkanMemoryBudgetCalculatorTest, AnOverspentBudgetHasNothingAvailable) {
  VulkanMemoryBudget budget;
  budget.set_usage_bytes(900);
  budget.set_budget_bytes(800);
  EXPECT_EQ(budget.available_bytes(), 0u);
}

}  // namespace phase::infrastructure::vulkan
