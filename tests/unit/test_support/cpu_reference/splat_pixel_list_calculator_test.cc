#include "test_support/cpu_reference/splat_pixel_list_calculator.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

static domain::splat::ProjectedSplat SplatCovering(float depth, int min_x, int min_y, int max_x,
                                                   int max_y) {
  domain::splat::ProjectedSplat splat;
  splat.set_is_visible(true);
  splat.set_depth(depth);
  splat.extent().set_is_visible(true);
  splat.extent().set_pixel_min(Eigen::Vector2i(min_x, min_y));
  splat.extent().set_pixel_max(Eigen::Vector2i(max_x, max_y));
  return splat;
}

TEST(SplatPixelListCalculatorTest, ListsVisibleSplatsPerPixelNearestFirst) {
  domain::splat::ProjectedSplat hidden = SplatCovering(0.5f, 0, 0, 2, 1);
  hidden.set_is_visible(false);
  const std::vector<domain::splat::ProjectedSplat> projected = {
      SplatCovering(2.0f, 0, 0, 2, 1), hidden, SplatCovering(1.0f, 1, 0, 2, 1)};
  const SplatPixelLists lists = SplatPixelListCalculator::Run(projected, 2, 1);
  EXPECT_EQ(lists.depth_sorted, (std::vector<int>{2, 0}));
  EXPECT_EQ(lists.offsets, (std::vector<int>{0, 1, 3}));
  EXPECT_EQ(lists.splats, (std::vector<int>{0, 2, 0}));
}

TEST(SplatPixelListCalculatorTest, EqualDepthsKeepTheIndexOrder) {
  const std::vector<domain::splat::ProjectedSplat> projected = {SplatCovering(1.0f, 0, 0, 1, 1),
                                                                SplatCovering(1.0f, 0, 0, 1, 1)};
  const SplatPixelLists lists = SplatPixelListCalculator::Run(projected, 1, 1);
  EXPECT_EQ(lists.splats, (std::vector<int>{0, 1}));
}

}  // namespace phase::core::geometry
