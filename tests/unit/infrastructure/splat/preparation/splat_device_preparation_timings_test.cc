#include "infrastructure/splat/preparation/splat_device_preparation_timings.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::splat {

TEST(SplatDevicePreparationTimingsTest, KeepsTheValuesItIsGiven) {
  SplatDevicePreparationTimings value;
  value.set_projection_milliseconds(2.5);
  EXPECT_EQ(value.projection_milliseconds(), 2.5);
  value.set_sort_milliseconds(2.5);
  EXPECT_EQ(value.sort_milliseconds(), 2.5);
  value.set_visible_splat_count(7);
  EXPECT_EQ(value.visible_splat_count(), 7);
  value.set_tile_entry_count(7);
  EXPECT_EQ(value.tile_entry_count(), 7);
}

}  // namespace phase::infrastructure::splat
