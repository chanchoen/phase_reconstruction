#include "core/geometry/subset_selection/evenly_spaced_index_calculator.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

TEST(EvenlySpacedIndexCalculatorTest, TakesEveryIndexWhenAskedForAsManyOrMore) {
  EXPECT_EQ(EvenlySpacedIndexCalculator::Run(3, 3), (std::vector<std::size_t>{0, 1, 2}));
  EXPECT_EQ(EvenlySpacedIndexCalculator::Run(3, 10), (std::vector<std::size_t>{0, 1, 2}));
}

TEST(EvenlySpacedIndexCalculatorTest, SpreadsFewerIndicesOverTheWholeSequenceFromTheFirst) {
  EXPECT_EQ(EvenlySpacedIndexCalculator::Run(12, 3), (std::vector<std::size_t>{0, 4, 8}));
  EXPECT_EQ(EvenlySpacedIndexCalculator::Run(10, 4), (std::vector<std::size_t>{0, 2, 5, 7}));
  EXPECT_EQ(EvenlySpacedIndexCalculator::Run(5, 1), (std::vector<std::size_t>{0}));
}

TEST(EvenlySpacedIndexCalculatorTest, GivesNothingForNoIndicesOrNoneWanted) {
  EXPECT_TRUE(EvenlySpacedIndexCalculator::Run(0, 4).empty());
  EXPECT_TRUE(EvenlySpacedIndexCalculator::Run(4, 0).empty());
}

}  // namespace phase::core::geometry
