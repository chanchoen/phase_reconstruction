#include "core/geometry/clustering/disjoint_set_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace phase::core::geometry {

TEST(DisjointSetCalculatorTest, EveryElementPointsAtTheSmallestElementOfItsSet) {
  DisjointSetCalculator::Pairs pairs(3, 2);
  pairs << 4, 2, 2, 3, 5, 1;

  const DisjointSets sets = DisjointSetCalculator::Run(6, pairs);

  EXPECT_EQ(sets.roots(), (std::vector<std::uint32_t>{0, 1, 2, 2, 2, 1}));
}

TEST(DisjointSetCalculatorTest, MarksOnlyThePairsThatJoinTwoSets) {
  DisjointSetCalculator::Pairs pairs(4, 2);
  pairs << 0, 1, 1, 2, 0, 2, 3, 3;

  const DisjointSets sets = DisjointSetCalculator::Run(4, pairs);

  EXPECT_EQ(sets.is_joining(), (std::vector<std::uint8_t>{1, 1, 0, 0}));
  EXPECT_EQ(sets.roots(), (std::vector<std::uint32_t>{0, 0, 0, 3}));
}

TEST(DisjointSetCalculatorTest, WithoutPairsEveryElementIsItsOwnSet) {
  const DisjointSets sets = DisjointSetCalculator::Run(3, DisjointSetCalculator::Pairs(0, 2));

  EXPECT_EQ(sets.roots(), (std::vector<std::uint32_t>{0, 1, 2}));
  EXPECT_TRUE(sets.is_joining().empty());
}

}  // namespace phase::core::geometry
