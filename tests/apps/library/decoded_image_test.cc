#include "phase/decoded_image.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <utility>
#include <vector>

namespace phase {

TEST(DecodedImageTest, IsEmptyUntilItIsFilled) {
  const DecodedImage image;
  EXPECT_EQ(image.width(), 0);
  EXPECT_EQ(image.height(), 0);
  EXPECT_TRUE(image.pixels().empty());
}

TEST(DecodedImageTest, KeepsItsSizeAndTakesAMovedPixelBuffer) {
  std::vector<std::uint8_t> buffer(2 * 1 * 3, 7);
  const std::uint8_t* const buffer_data = buffer.data();
  DecodedImage image;
  image.set_width(2);
  image.set_height(1);
  image.pixels() = std::move(buffer);
  EXPECT_EQ(image.width(), 2);
  EXPECT_EQ(image.height(), 1);
  EXPECT_EQ(image.pixels().data(), buffer_data);
  image.set_pixels(std::vector<std::uint8_t>{1, 2, 3});
  EXPECT_EQ(image.pixels(), (std::vector<std::uint8_t>{1, 2, 3}));
}

}  // namespace phase
