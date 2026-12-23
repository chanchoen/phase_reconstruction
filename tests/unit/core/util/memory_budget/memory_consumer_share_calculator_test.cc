#include "core/util/memory_budget/memory_consumer_share_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

namespace phase::core::util {

static MemoryConsumerDemand Demand(const std::string& name, std::size_t minimum_bytes,
                                   std::size_t wanted_bytes, int priority) {
  MemoryConsumerDemand demand;
  demand.set_name(name);
  demand.set_minimum_bytes(minimum_bytes);
  demand.set_wanted_bytes(wanted_bytes);
  demand.set_priority(priority);
  return demand;
}

TEST(MemoryConsumerDemandTest, StartsEmpty) {
  const MemoryConsumerDemand demand;
  EXPECT_EQ(demand.name(), "");
  EXPECT_EQ(demand.minimum_bytes(), 0u);
  EXPECT_EQ(demand.wanted_bytes(), 0u);
  EXPECT_EQ(demand.priority(), 0);
}

TEST(MemoryConsumerDemandTest, KeepsTheValuesItIsGiven) {
  MemoryConsumerDemand demand;
  demand.set_name("splats");
  demand.set_minimum_bytes(100);
  demand.set_wanted_bytes(400);
  demand.set_priority(2);
  EXPECT_EQ(demand.name(), "splats");
  EXPECT_EQ(demand.minimum_bytes(), 100u);
  EXPECT_EQ(demand.wanted_bytes(), 400u);
  EXPECT_EQ(demand.priority(), 2);
}

TEST(MemoryConsumerShareCalculatorTest, GivesEveryoneTheirWishWhenTheBudgetSuffices) {
  const std::vector<MemoryConsumerShare> shares = MemoryConsumerShareCalculator::Run(
      1000,
      {Demand("splats", 100, 400, 2), Demand("points", 0, 300, 1), Demand("meshes", 50, 200, 1)});
  ASSERT_EQ(shares.size(), 3u);
  EXPECT_EQ(shares[0].name(), "splats");
  EXPECT_EQ(shares[0].allowed_bytes(), 400u);
  EXPECT_EQ(shares[1].allowed_bytes(), 300u);
  EXPECT_EQ(shares[2].allowed_bytes(), 200u);
}

TEST(MemoryConsumerShareCalculatorTest, ServesMinimumsFirstThenHigherPrioritiesThenSplitsEvenly) {
  const std::vector<MemoryConsumerShare> shares = MemoryConsumerShareCalculator::Run(
      1000, {Demand("points", 100, 900, 1), Demand("splats", 200, 600, 2),
             Demand("meshes", 100, 500, 1)});
  EXPECT_EQ(shares[1].allowed_bytes(), 600u);
  const std::size_t rest = 1000 - 600;
  EXPECT_EQ(shares[0].allowed_bytes() + shares[2].allowed_bytes(), rest);
  EXPECT_GE(shares[0].allowed_bytes(), 100u);
  EXPECT_GE(shares[2].allowed_bytes(), 100u);
  EXPECT_GT(shares[0].allowed_bytes(), shares[2].allowed_bytes());
}

TEST(MemoryConsumerShareCalculatorTest, ShortBudgetsGoToTheMinimumsByPriority) {
  const std::vector<MemoryConsumerShare> shares = MemoryConsumerShareCalculator::Run(
      150, {Demand("points", 100, 900, 1), Demand("splats", 100, 600, 2)});
  EXPECT_EQ(shares[1].allowed_bytes(), 100u);
  EXPECT_EQ(shares[0].allowed_bytes(), 50u);
}

}  // namespace phase::core::util
