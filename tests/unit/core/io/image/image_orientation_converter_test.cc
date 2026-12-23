#include "core/io/image/image_orientation_converter.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/frame/rgb_image.h"

namespace phase::core::io {

static domain::frame::RgbImage NumberedImage(int width, int height) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  for (int index = 0; index < width * height; ++index) {
    pixels.insert(pixels.end(), {static_cast<std::uint8_t>(index), 0, 0});
  }
  return image;
}

static std::vector<int> Values(const domain::frame::RgbImage& image) {
  std::vector<int> values;
  const std::vector<std::uint8_t>& pixels = image.pixels();
  for (std::size_t index = 0; index < pixels.size(); index += 3) {
    values.push_back(pixels[index]);
  }
  return values;
}

TEST(ImageOrientationConverter, AppliesTheEightExifOrientations) {
  const domain::frame::RgbImage image = NumberedImage(3, 2);
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 1)), (std::vector<int>{0, 1, 2, 3, 4, 5}));
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 2)), (std::vector<int>{2, 1, 0, 5, 4, 3}));
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 3)), (std::vector<int>{5, 4, 3, 2, 1, 0}));
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 4)), (std::vector<int>{3, 4, 5, 0, 1, 2}));
  const domain::frame::RgbImage rotated = ImageOrientationConverter::Run(image, 6);
  EXPECT_EQ(rotated.width(), 2);
  EXPECT_EQ(rotated.height(), 3);
  EXPECT_EQ(Values(rotated), (std::vector<int>{3, 0, 4, 1, 5, 2}));
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 8)), (std::vector<int>{2, 5, 1, 4, 0, 3}));
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 5)), (std::vector<int>{0, 3, 1, 4, 2, 5}));
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 7)), (std::vector<int>{5, 2, 4, 1, 3, 0}));
  EXPECT_EQ(Values(ImageOrientationConverter::Run(image, 0)), Values(image));
}

}  // namespace phase::core::io
