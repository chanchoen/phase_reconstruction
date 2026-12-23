#include "core/geometry/image/gray_image_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace phase::core::geometry {

TEST(GrayImageCalculatorTest, WeighsTheChannelsOfEachPixelInRowOrder) {
  domain::frame::RgbImage image;
  image.set_width(2);
  image.set_height(1);
  image.set_pixels({255, 0, 0, 0, 0, 255});
  const std::vector<float> gray = GrayImageCalculator::Run(image);
  ASSERT_EQ(gray.size(), 2u);
  EXPECT_FLOAT_EQ(gray[0], 0.299f * 255.0f);
  EXPECT_FLOAT_EQ(gray[1], 0.114f * 255.0f);
}

TEST(GrayImageCalculatorTest, KeepsAGrayPixelAtItsCodeValue) {
  domain::frame::RgbImage image;
  image.set_width(1);
  image.set_height(1);
  image.set_pixels({128, 128, 128});
  EXPECT_NEAR(GrayImageCalculator::Run(image)[0], 128.0f, 1e-3f);
}

TEST(GrayImageCalculatorTest, ReturnsNothingForAnEmptyImage) {
  EXPECT_TRUE(GrayImageCalculator::Run(domain::frame::RgbImage()).empty());
}

}  // namespace phase::core::geometry
