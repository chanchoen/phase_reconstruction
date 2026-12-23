#include "core/util/memory_budget/host_cache_budget_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

namespace phase::core::util {

struct HostCacheRun {
  static constexpr std::uint64_t kGibibyte_ = std::uint64_t{1} << 30;
};

static HostCacheBudgets BudgetsOf(std::size_t view_image_bytes, std::size_t graph_artifact_bytes) {
  HostCacheBudgets budgets;
  budgets.set_view_image_bytes(view_image_bytes);
  budgets.set_graph_artifact_bytes(graph_artifact_bytes);
  return budgets;
}

TEST(HostCacheBudgetCalculatorTest, UnknownFreeMemoryKeepsTheDefaultBudgets) {
  const HostCacheBudgets budgets = HostCacheBudgetCalculator::Run(HostCacheUsage{});
  EXPECT_EQ(budgets.view_image_bytes(), HostCacheBudgetCalculator::kViewImageWantedBytes_);
  EXPECT_EQ(budgets.graph_artifact_bytes(), HostCacheBudgetCalculator::kGraphArtifactWantedBytes_);
}

TEST(HostCacheBudgetCalculatorTest, PlentyOfMemoryGivesBothCachesTheirWish) {
  HostCacheUsage usage;
  usage.set_available_ram_bytes(64 * HostCacheRun::kGibibyte_);
  const HostCacheBudgets budgets = HostCacheBudgetCalculator::Run(usage);
  EXPECT_EQ(budgets.view_image_bytes(), HostCacheBudgetCalculator::kViewImageWantedBytes_);
  EXPECT_EQ(budgets.graph_artifact_bytes(), HostCacheBudgetCalculator::kGraphArtifactWantedBytes_);
}

TEST(HostCacheBudgetCalculatorTest, ScarceMemoryServesViewImagesBeforeGraphArtifacts) {
  HostCacheUsage usage;
  usage.set_available_ram_bytes(8 * HostCacheRun::kGibibyte_);
  const HostCacheBudgets budgets = HostCacheBudgetCalculator::Run(usage);
  EXPECT_EQ(budgets.view_image_bytes(), HostCacheBudgetCalculator::kViewImageWantedBytes_);
  EXPECT_LT(budgets.graph_artifact_bytes(), HostCacheBudgetCalculator::kGraphArtifactWantedBytes_);
  EXPECT_GE(budgets.graph_artifact_bytes(), HostCacheBudgetCalculator::kGraphArtifactMinimumBytes_);
}

TEST(HostCacheBudgetCalculatorTest, PressureShrinksTheBudgets) {
  HostCacheUsage usage;
  usage.set_available_ram_bytes(8 * HostCacheRun::kGibibyte_);
  const HostCacheBudgets normal = HostCacheBudgetCalculator::Run(usage);
  usage.set_pressure(domain::capability::MemoryPressure::kCritical);
  const HostCacheBudgets critical = HostCacheBudgetCalculator::Run(usage);
  EXPECT_LT(critical.view_image_bytes() + critical.graph_artifact_bytes(),
            normal.view_image_bytes() + normal.graph_artifact_bytes());
  EXPECT_GE(critical.view_image_bytes(), HostCacheBudgetCalculator::kViewImageMinimumBytes_);
}

TEST(HostCacheBudgetCalculatorTest, ARequestedGraphBudgetIsTheGraphWish) {
  HostCacheUsage usage;
  usage.set_available_ram_bytes(64 * HostCacheRun::kGibibyte_);
  usage.set_requested_graph_artifact_bytes(HostCacheRun::kGibibyte_);
  EXPECT_EQ(HostCacheBudgetCalculator::Run(usage).graph_artifact_bytes(), HostCacheRun::kGibibyte_);
}

TEST(HostCacheBudgetCalculatorTest, SmallChangesAreNotWorthApplying) {
  const HostCacheBudgets applied = BudgetsOf(1000, 1000);
  EXPECT_FALSE(HostCacheBudgetCalculator::HasChangedEnough(applied, BudgetsOf(1100, 900)));
  EXPECT_TRUE(HostCacheBudgetCalculator::HasChangedEnough(applied, BudgetsOf(1300, 1000)));
  EXPECT_TRUE(HostCacheBudgetCalculator::HasChangedEnough(applied, BudgetsOf(1000, 700)));
  EXPECT_TRUE(HostCacheBudgetCalculator::HasChangedEnough({}, applied));
}

}  // namespace phase::core::util
