#include "domain/splat/rasterizer_memory_budget.h"

#include <gtest/gtest.h>

namespace phase::domain::splat {

TEST(SplatRasterizerMemoryBudgetTest, StartsWithoutABudgetAndValid) {
  const SplatRasterizerMemoryBudget budget;
  EXPECT_EQ(budget.bytes(), 0u);
  EXPECT_FALSE(budget.covers_host_memory());
  EXPECT_EQ(budget.tile_entry_bytes_bound(), 0u);
  EXPECT_TRUE(budget.IsValid());
}

TEST(SplatRasterizerMemoryBudgetTest, KeepsTheFieldsItIsGiven) {
  SplatRasterizerMemoryBudget budget;
  budget.set_bytes(4096);
  budget.set_covers_host_memory(true);
  budget.set_tile_entry_bytes_bound(1024);
  EXPECT_EQ(budget.bytes(), 4096u);
  EXPECT_TRUE(budget.covers_host_memory());
  EXPECT_EQ(budget.tile_entry_bytes_bound(), 1024u);
  EXPECT_TRUE(budget.IsValid());
}

TEST(SplatRasterizerMemoryBudgetTest, ABudgetCoveringHostMemoryNeedsBytes) {
  SplatRasterizerMemoryBudget budget;
  budget.set_covers_host_memory(true);
  EXPECT_FALSE(budget.IsValid());
  budget.set_bytes(1);
  EXPECT_TRUE(budget.IsValid());
}

}  // namespace phase::domain::splat
