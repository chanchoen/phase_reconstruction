#include "infrastructure/splat/preparation/splat_projected_frame.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::splat {

TEST(SplatProjectedFrameTest, KeepsTheValuesItIsGiven) {
  SplatProjectedFrame value;
  value.set_is_projected(true);
  EXPECT_EQ(value.is_projected(), true);
  value.set_count(7);
  EXPECT_EQ(value.count(), 7u);
  value.set_visible_count(7);
  EXPECT_EQ(value.visible_count(), 7u);
  value.set_entry_count(7);
  EXPECT_EQ(value.entry_count(), 7u);
  value.set_tile_count(7);
  EXPECT_EQ(value.tile_count(), 7u);
  value.set_tile_size(7);
  EXPECT_EQ(value.tile_size(), 7);
  value.set_tile_count_x(7);
  EXPECT_EQ(value.tile_count_x(), 7);
  value.set_tile_count_y(7);
  EXPECT_EQ(value.tile_count_y(), 7);
  value.set_image_width(7);
  EXPECT_EQ(value.image_width(), 7);
  value.set_image_height(7);
  EXPECT_EQ(value.image_height(), 7);
  value.set_cull_tiles(7);
  EXPECT_EQ(value.cull_tiles(), 7);
  value.set_min_alpha(2.5f);
  EXPECT_EQ(value.min_alpha(), 2.5f);
  value.set_page_capacity(7);
  EXPECT_EQ(value.page_capacity(), 7);
}

}  // namespace phase::infrastructure::splat
