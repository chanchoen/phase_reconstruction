#include "domain/frame/rgb_image.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace phase::domain::frame {

TEST(RgbImageTest, StartsEmptyAndIsNotValid) {
  const RgbImage image;
  EXPECT_EQ(image.width(), 0);
  EXPECT_EQ(image.height(), 0);
  EXPECT_TRUE(image.pixels().empty());
  EXPECT_FALSE(image.IsValid());
}

TEST(RgbImageTest, KeepsTheFieldsItIsGiven) {
  const std::vector<std::uint8_t> pixels(2 * 1 * RgbImage::kChannelCount_, 7);
  RgbImage image;
  image.set_width(2);
  image.set_height(1);
  image.set_pixels(pixels);
  EXPECT_EQ(image.width(), 2);
  EXPECT_EQ(image.height(), 1);
  EXPECT_EQ(image.pixels(), pixels);
  EXPECT_TRUE(image.IsValid());
}

TEST(RgbImageTest, NeedsThreeCodesPerPixel) {
  RgbImage image;
  image.set_width(2);
  image.set_height(2);
  image.pixels().assign(2 * 2 * 2, 0);
  EXPECT_FALSE(image.IsValid());
  image.pixels().resize(2 * 2 * RgbImage::kChannelCount_);
  EXPECT_TRUE(image.IsValid());
  EXPECT_FLOAT_EQ(RgbImage::kMaxCodeValue_, 255.0f);
}

}  // namespace phase::domain::frame
