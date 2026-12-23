#include "core/module/reconstruction/training/optimization_memory_state.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::core::module {

TEST(OptimizationMemoryStateTest, StartsWithoutBudgetCapOrWarnings) {
  const OptimizationMemoryState state;
  EXPECT_EQ(state.budget().bytes(), 0u);
  EXPECT_EQ(state.backend().tile_entry_bytes_bound(), 0u);
  EXPECT_FALSE(state.is_growth_memory_warned());
  EXPECT_EQ(state.growth_suggested_count(), 0u);
  EXPECT_EQ(state.memory_cap_count(), 0u);
  EXPECT_TRUE(state.growth_warnings().empty());
}

TEST(OptimizationMemoryStateTest, KeepsTheFieldsItIsGiven) {
  domain::splat::SplatRasterizerMemoryBudget budget;
  budget.set_bytes(1024);
  geometry::OptimizationMemoryBackend backend;
  backend.set_tile_entry_bytes_bound(64);
  const std::vector<std::string> warnings = {"grows past the budget"};
  OptimizationMemoryState state;
  state.set_budget(budget);
  state.set_backend(backend);
  state.set_is_growth_memory_warned(true);
  state.set_growth_suggested_count(30);
  state.set_memory_cap_count(40);
  state.set_growth_warnings(warnings);
  EXPECT_EQ(state.budget().bytes(), 1024u);
  EXPECT_EQ(state.backend().tile_entry_bytes_bound(), 64u);
  EXPECT_TRUE(state.is_growth_memory_warned());
  EXPECT_EQ(state.growth_suggested_count(), 30u);
  EXPECT_EQ(state.memory_cap_count(), 40u);
  EXPECT_EQ(state.growth_warnings(), warnings);
}

TEST(OptimizationMemoryStateTest, EditsItsValuesInPlace) {
  OptimizationMemoryState state;
  state.budget().set_covers_host_memory(true);
  state.backend().set_tile_entries_per_gaussian(2.0);
  state.growth_warnings().push_back("warning");
  EXPECT_TRUE(state.budget().covers_host_memory());
  EXPECT_EQ(state.backend().tile_entries_per_gaussian(), 2.0);
  EXPECT_EQ(state.growth_warnings().size(), 1u);
}

}  // namespace phase::core::module
