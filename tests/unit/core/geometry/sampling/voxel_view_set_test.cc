#include "core/geometry/sampling/voxel_view_set.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(VoxelViewSetTest, AddsEachViewOnce) {
  VoxelViewSet views;

  EXPECT_TRUE(views.AddView(3, VoxelViewSet::kMaxViewCount_));
  EXPECT_FALSE(views.AddView(3, VoxelViewSet::kMaxViewCount_));
  EXPECT_TRUE(views.AddView(5, VoxelViewSet::kMaxViewCount_));

  EXPECT_EQ(views.view_count(), 2u);
}

TEST(VoxelViewSetTest, StopsAtTheGivenCountAndAtTheFixedCap) {
  VoxelViewSet capped;
  EXPECT_TRUE(capped.AddView(0, 2));
  EXPECT_TRUE(capped.AddView(1, 2));
  EXPECT_FALSE(capped.AddView(2, 2));
  EXPECT_EQ(capped.view_count(), 2u);

  VoxelViewSet full;
  for (int view = 0; view < 10; ++view) {
    full.AddView(view, 10);
  }
  EXPECT_EQ(full.view_count(), VoxelViewSet::kMaxViewCount_);
}

}  // namespace phase::core::geometry
