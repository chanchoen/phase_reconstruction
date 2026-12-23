#include "core/geometry/subset_selection/holdout_view_splitter.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

namespace phase::core::geometry {

TEST(HoldoutViewSplitter, WithoutAnIntervalEveryViewIsOptimized) {
  const HoldoutViewSplit split = HoldoutViewSplitter::Run({"a", "b", "c"}, 3, 0);
  EXPECT_EQ(split.optimization_indices(), (std::vector<std::size_t>{0, 1, 2}));
  EXPECT_TRUE(split.holdout_indices().empty());
  EXPECT_FALSE(split.name_split().has_value());
}

TEST(HoldoutViewSplitter, FewOrUnnamedViewsHoldNothingOut) {
  EXPECT_TRUE(HoldoutViewSplitter::Run({"a", "b"}, 2, 3).holdout_indices().empty());
  EXPECT_TRUE(HoldoutViewSplitter::Run({}, 4, 2).holdout_indices().empty());
  EXPECT_EQ(HoldoutViewSplitter::Run({}, 4, 2).optimization_indices().size(), 4u);
}

TEST(HoldoutViewSplitter, EveryNthNameIsHeldOutAsAViewIndex) {
  const std::vector<std::string> names = {"frame_3", "frame_1", "frame_2", "frame_4"};
  const HoldoutViewSplit split = HoldoutViewSplitter::Run(names, names.size(), 2);
  ASSERT_TRUE(split.name_split().has_value());
  EXPECT_EQ(split.optimization_indices().size() + split.holdout_indices().size(), names.size());
  EXPECT_FALSE(split.holdout_indices().empty());
  for (const std::size_t index : split.holdout_indices()) {
    EXPECT_LT(index, names.size());
  }
}

}  // namespace phase::core::geometry
