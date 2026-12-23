#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::splat {

TEST(VulkanSplatDeviceFrameTest, KeepsTheValuesItIsGiven) {
  VulkanSplatDeviceFrame value;
  value.set_image_width(7);
  EXPECT_EQ(value.image_width(), 7);
  value.set_image_height(7);
  EXPECT_EQ(value.image_height(), 7);
  value.set_splat_count(7);
  EXPECT_EQ(value.splat_count(), 7);
  value.set_tile_size(7);
  EXPECT_EQ(value.tile_size(), 7);
  value.set_tile_count_x(7);
  EXPECT_EQ(value.tile_count_x(), 7);
  value.set_tile_count_y(7);
  EXPECT_EQ(value.tile_count_y(), 7);
  value.set_tile_entry_count(7);
  EXPECT_EQ(value.tile_entry_count(), 7);
  value.set_band_row_begin(7);
  EXPECT_EQ(value.band_row_begin(), 7);
  value.set_band_row_end(7);
  EXPECT_EQ(value.band_row_end(), 7);
}

}  // namespace phase::infrastructure::splat
