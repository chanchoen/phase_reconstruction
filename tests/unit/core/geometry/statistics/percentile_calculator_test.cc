#include "core/geometry/statistics/percentile_calculator.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

static std::vector<float> CountUpTo(int last) {
  std::vector<float> values;
  for (int value = last; value >= 0; --value) {
    values.push_back(static_cast<float>(value));
  }
  return values;
}

static PercentileRank Rank(PercentileRounding rounding, PercentilePrecision precision) {
  PercentileRank rank;
  rank.set_rounding(rounding);
  rank.set_precision(precision);
  return rank;
}

TEST(PercentileCalculatorTest, NearestRoundsHalfRanksAwayFromZero) {
  const PercentileRank nearest = Rank(PercentileRounding::kNearest, PercentilePrecision::kDouble);
  std::vector<float> values = CountUpTo(3);
  EXPECT_EQ(PercentileCalculator::Run(&values, 0.5, nearest), 2.0f);
  values = CountUpTo(25);
  EXPECT_EQ(PercentileCalculator::Run(&values, 0.02, nearest), 1.0f);
  EXPECT_EQ(PercentileCalculator::Run(&values, 0.98, nearest), 25.0f);
}

TEST(PercentileCalculatorTest, FloorAndCeilBracketTheScaledRank) {
  std::vector<float> values = CountUpTo(10);
  EXPECT_EQ(PercentileCalculator::Run(
                &values, 0.25, Rank(PercentileRounding::kFloor, PercentilePrecision::kDouble)),
            2.0f);
  EXPECT_EQ(PercentileCalculator::Run(
                &values, 0.25, Rank(PercentileRounding::kCeil, PercentilePrecision::kDouble)),
            3.0f);
}

TEST(PercentileCalculatorTest, SinglePrecisionRoundsTheScaledRankBeforeFloorOrCeil) {
  EXPECT_EQ(PercentileCalculator::RankOf(
                21, 0.95f, Rank(PercentileRounding::kFloor, PercentilePrecision::kSingle)),
            19u);
  EXPECT_EQ(PercentileCalculator::RankOf(
                21, 0.95f, Rank(PercentileRounding::kFloor, PercentilePrecision::kDouble)),
            18u);
  EXPECT_EQ(PercentileCalculator::RankOf(
                21, 0.05f, Rank(PercentileRounding::kCeil, PercentilePrecision::kSingle)),
            1u);
  EXPECT_EQ(PercentileCalculator::RankOf(
                21, 0.05f, Rank(PercentileRounding::kCeil, PercentilePrecision::kDouble)),
            2u);
}

TEST(PercentileCalculatorTest, FractionsOutsideZeroAndOneTakeTheEnds) {
  const PercentileRank floor_rank = Rank(PercentileRounding::kFloor, PercentilePrecision::kSingle);
  std::vector<float> values = CountUpTo(4);
  EXPECT_EQ(PercentileCalculator::Run(&values, -0.5, floor_rank), 0.0f);
  EXPECT_EQ(PercentileCalculator::Run(&values, 1.5, floor_rank), 4.0f);
}

TEST(PercentileCalculatorTest, NoValuesHaveAPercentileOfZero) {
  std::vector<float> values;
  EXPECT_EQ(PercentileCalculator::Run(&values, 0.5, PercentileRank{}), 0.0f);
  EXPECT_EQ(PercentileCalculator::RankOf(0, 0.5, PercentileRank{}), 0u);
}

}  // namespace phase::core::geometry
