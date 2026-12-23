#include "core/geometry/subset_selection/holdout_split_calculator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace phase::core::geometry {

static std::vector<std::string> MakeNames(int count) {
  std::vector<std::string> names;
  for (int index = 0; index < count; ++index) {
    char name[32];
    std::snprintf(name, sizeof(name), "frame_%03d.jpg", index);
    names.emplace_back(name);
  }
  return names;
}

static HoldoutSelection EveryNth(int every_nth) {
  HoldoutSelection selection;
  selection.set_every_nth(every_nth);
  return selection;
}

static HoldoutSelection List(const std::vector<std::string>& names) {
  HoldoutSelection selection;
  selection.set_kind(HoldoutRuleKind::kList);
  selection.set_holdout_names(names);
  return selection;
}

TEST(HoldoutSplitCalculator, DefaultHoldsOutEveryEighthSortedName) {
  const HoldoutSplit split = HoldoutSplitCalculator::Run(MakeNames(20), HoldoutSelection{});
  EXPECT_EQ(split.holdout_names(),
            (std::vector<std::string>{"frame_000.jpg", "frame_008.jpg", "frame_016.jpg"}));
  ASSERT_EQ(split.optimization_names().size(), 17u);
  EXPECT_EQ(split.optimization_names().front(), "frame_001.jpg");
  EXPECT_EQ(split.optimization_names().back(), "frame_019.jpg");
  EXPECT_TRUE(std::is_sorted(split.optimization_names().begin(), split.optimization_names().end()));
}

TEST(HoldoutSplitCalculator, EveryNthDependsOnlyOnTheSetOfNames) {
  const std::vector<std::string> sorted = MakeNames(30);
  std::vector<std::string> shuffled = sorted;
  std::mt19937 engine(7);
  std::shuffle(shuffled.begin(), shuffled.end(), engine);
  ASSERT_NE(shuffled, sorted);
  const HoldoutSplit expected = HoldoutSplitCalculator::Run(sorted, EveryNth(3));
  const HoldoutSplit actual = HoldoutSplitCalculator::Run(shuffled, EveryNth(3));
  EXPECT_EQ(actual.holdout_names(), expected.holdout_names());
  EXPECT_EQ(actual.optimization_names(), expected.optimization_names());
  EXPECT_EQ(expected.holdout_names().size(), 10u);
  EXPECT_EQ(expected.holdout_names()[1], "frame_003.jpg");
}

TEST(HoldoutSplitCalculator, EveryNthSortsByteWise) {
  const HoldoutSplit split =
      HoldoutSplitCalculator::Run({"b.png", "a10.png", "a2.png", "B.png"}, EveryNth(2));
  EXPECT_EQ(split.holdout_names(), (std::vector<std::string>{"B.png", "a2.png"}));
  EXPECT_EQ(split.optimization_names(), (std::vector<std::string>{"a10.png", "b.png"}));
}

TEST(HoldoutSplitCalculator, ListHoldsOutExactlyTheNamedImages) {
  const HoldoutSplit split = HoldoutSplitCalculator::Run(
      MakeNames(6), List({"frame_004.jpg", "frame_001.jpg", "frame_004.jpg"}));
  EXPECT_EQ(split.holdout_names(), (std::vector<std::string>{"frame_001.jpg", "frame_004.jpg"}));
  EXPECT_EQ(split.optimization_names(),
            (std::vector<std::string>{"frame_000.jpg", "frame_002.jpg", "frame_003.jpg",
                                      "frame_005.jpg"}));
}

TEST(HoldoutSplitCalculator, ListNamingAnUnknownImageIsRejectedWithTheName) {
  const HoldoutSplit split = HoldoutSplitCalculator::Run(
      MakeNames(6), List({"frame_001.jpg", "missing.jpg", "also_missing.jpg"}));
  EXPECT_EQ(split.failure(), HoldoutSplitFailure::kUnknownListedName);
  EXPECT_EQ(split.failure_image_name(), "missing.jpg");
  EXPECT_EQ(split.missing_name_count(), 2u);
  EXPECT_TRUE(split.holdout_names().empty());
}

TEST(HoldoutSplitCalculator, RejectsDegenerateSplits) {
  EXPECT_EQ(HoldoutSplitCalculator::Run(MakeNames(10), EveryNth(1)).failure(),
            HoldoutSplitFailure::kIntervalTooSmall);
  EXPECT_EQ(HoldoutSplitCalculator::Run(MakeNames(10), EveryNth(0)).failure(),
            HoldoutSplitFailure::kIntervalTooSmall);
  EXPECT_EQ(HoldoutSplitCalculator::Run(MakeNames(1), EveryNth(8)).failure(),
            HoldoutSplitFailure::kNoOptimizationImage);
  EXPECT_EQ(HoldoutSplitCalculator::Run({}, EveryNth(8)).failure(),
            HoldoutSplitFailure::kNoHoldoutImage);
  EXPECT_EQ(HoldoutSplitCalculator::Run(MakeNames(4), List({})).failure(),
            HoldoutSplitFailure::kEmptyHoldoutList);
  EXPECT_EQ(
      HoldoutSplitCalculator::Run(MakeNames(2), List({"frame_000.jpg", "frame_001.jpg"})).failure(),
      HoldoutSplitFailure::kNoOptimizationImage);
}

TEST(HoldoutSplitCalculator, RejectsDuplicatedImageNames) {
  const HoldoutSplit split = HoldoutSplitCalculator::Run({"a.png", "b.png", "a.png"}, EveryNth(2));
  EXPECT_EQ(split.failure(), HoldoutSplitFailure::kDuplicatedImageName);
  EXPECT_EQ(split.failure_image_name(), "a.png");
}

}  // namespace phase::core::geometry
