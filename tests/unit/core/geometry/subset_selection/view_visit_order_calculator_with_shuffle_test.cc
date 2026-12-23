#include "core/geometry/subset_selection/view_visit_order_calculator_with_shuffle.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <vector>

namespace phase::core::geometry {

TEST(ViewVisitOrderCalculatorWithShuffle, OrderIsAPermutationOfEveryView) {
  std::mt19937 engine(7);
  std::vector<int> order = ViewVisitOrderCalculatorWithShuffle::Run(97, &engine);
  ASSERT_EQ(order.size(), 97u);
  std::sort(order.begin(), order.end());
  for (int index = 0; index < 97; ++index) {
    EXPECT_EQ(order[static_cast<std::size_t>(index)], index);
  }
}

TEST(ViewVisitOrderCalculatorWithShuffle, SameSeedGivesSameOrderAndEpochsDiffer) {
  std::mt19937 first_engine(11);
  std::mt19937 second_engine(11);
  const std::vector<int> first = ViewVisitOrderCalculatorWithShuffle::Run(50, &first_engine);
  const std::vector<int> second = ViewVisitOrderCalculatorWithShuffle::Run(50, &second_engine);
  EXPECT_EQ(first, second);
  const std::vector<int> next_epoch = ViewVisitOrderCalculatorWithShuffle::Run(50, &first_engine);
  EXPECT_NE(first, next_epoch);
  std::vector<int> identity(50);
  for (int index = 0; index < 50; ++index) {
    identity[static_cast<std::size_t>(index)] = index;
  }
  EXPECT_NE(first, identity);
}

TEST(ViewVisitOrderCalculatorWithShuffle, EveryPositionIsReachable) {
  std::mt19937 engine(3);
  std::vector<int> first_position_counts(4, 0);
  for (int trial = 0; trial < 4000; ++trial) {
    const std::vector<int> order = ViewVisitOrderCalculatorWithShuffle::Run(4, &engine);
    first_position_counts[static_cast<std::size_t>(order.front())] += 1;
  }
  for (const auto& count : first_position_counts) {
    EXPECT_GT(count, 850);
    EXPECT_LT(count, 1150);
  }
}

TEST(ViewVisitOrderCalculatorWithShuffle, DegenerateInputsGiveEmptyOrSingleOrders) {
  std::mt19937 engine(1);
  EXPECT_TRUE(ViewVisitOrderCalculatorWithShuffle::Run(0, &engine).empty());
  EXPECT_TRUE(ViewVisitOrderCalculatorWithShuffle::Run(-3, &engine).empty());
  EXPECT_TRUE(ViewVisitOrderCalculatorWithShuffle::Run(5, nullptr).empty());
  EXPECT_EQ(ViewVisitOrderCalculatorWithShuffle::Run(1, &engine), std::vector<int>{0});
}

}  // namespace phase::core::geometry
