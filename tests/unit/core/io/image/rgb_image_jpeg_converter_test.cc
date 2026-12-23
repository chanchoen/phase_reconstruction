#include "core/io/image/rgb_image_jpeg_converter.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace phase::core::io {

TEST(RgbImageJpegConverterTest, EncodesAnImageAsJpegBytes) {
  domain::frame::RgbImage image;
  image.set_width(16);
  image.set_height(8);
  image.pixels().assign(16 * 8 * 3, 100);
  const std::vector<std::uint8_t> encoded = RgbImageJpegConverter::Run(image, 90);
  ASSERT_GT(encoded.size(), 4u);
  EXPECT_EQ(encoded[0], 0xFF);
  EXPECT_EQ(encoded[1], 0xD8);
}

TEST(RgbImageJpegConverterTest, AnInvalidImageGivesNoBytes) {
  EXPECT_TRUE(RgbImageJpegConverter::Run(domain::frame::RgbImage(), 90).empty());
}

}  // namespace phase::core::io
