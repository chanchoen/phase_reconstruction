#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "core/geometry/image/image_downsample_calculator_with_area_average.h"

namespace phase::core::geometry {

static std::shared_ptr<domain::frame::RgbImage> PatternImage(int width, int height) {
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(width);
  image->set_height(height);
  std::vector<std::uint8_t>& pixels = image->pixels();
  pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      for (int channel = 0; channel < 3; ++channel) {
        pixels[(static_cast<std::size_t>(y) * width + x) * 3 + channel] =
            static_cast<std::uint8_t>((x * 37 + y * 11 + channel * 91 + (x * y) % 17) % 256);
      }
    }
  }
  return image;
}

TEST(RgbImageDownsampleCalculatorWithAreaAverageTest, MatchesTheFloatFilterWithinHalfACode) {
  const std::shared_ptr<domain::frame::RgbImage> image = PatternImage(175, 117);
  const std::shared_ptr<const domain::frame::RgbImage> result =
      RgbImageDownsampleCalculatorWithAreaAverage::Run(image, 160);
  ASSERT_EQ(result->width(), 160);
  ASSERT_EQ(result->height(), 107);
  const int width = image->width();
  const int height = image->height();
  const std::vector<std::uint8_t>& pixels = image->pixels();
  const int result_width = result->width();
  const int result_height = result->height();
  const std::vector<std::uint8_t>& result_pixels = result->pixels();
  for (int channel = 0; channel < 3; ++channel) {
    Eigen::MatrixXf plane(height, width);
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        plane(y, x) =
            static_cast<float>(pixels[(static_cast<std::size_t>(y) * width + x) * 3 + channel]) /
            255.0f;
      }
    }
    const Eigen::MatrixXf reference = *ImageDownsampleCalculatorWithAreaAverage::Run(plane, 160);
    ASSERT_EQ(reference.rows(), result_height);
    ASSERT_EQ(reference.cols(), result_width);
    for (int y = 0; y < result_height; ++y) {
      for (int x = 0; x < result_width; ++x) {
        const float code = static_cast<float>(
            result_pixels[(static_cast<std::size_t>(y) * result_width + x) * 3 + channel]);
        EXPECT_LE(std::abs(code - reference(y, x) * 255.0f), 0.5f + 1e-3f);
      }
    }
  }
}

TEST(RgbImageDownsampleCalculatorWithAreaAverageTest, IntegerFactorGivesRoundedBlockMeans) {
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(2);
  image->set_height(2);
  image->set_pixels({0, 10, 255, 1, 10, 255, 1, 10, 255, 1, 11, 255});
  const std::shared_ptr<const domain::frame::RgbImage> result =
      RgbImageDownsampleCalculatorWithAreaAverage::Run(image, 1);
  ASSERT_EQ(result->width(), 1);
  ASSERT_EQ(result->height(), 1);
  EXPECT_EQ(result->pixels()[0], 1);
  EXPECT_EQ(result->pixels()[1], 10);
  EXPECT_EQ(result->pixels()[2], 255);
}

TEST(RgbImageDownsampleCalculatorWithAreaAverageTest, OddSizesKeepTheirRoundedCodes) {
  const std::vector<std::uint8_t> seven_by_five = {36, 127, 181, 122, 199, 48, 187, 73, 135,
                                                   64, 155, 165, 156, 130, 82, 129, 74, 165};
  const std::vector<std::uint8_t> five_by_nine = {37,  128, 168, 128, 207, 54,  64,  155,
                                                  172, 159, 125, 85,  90,  181, 118, 183,
                                                  70,  109, 116, 162, 54,  209, 50,  135};
  const std::vector<std::uint8_t> eleven_by_thirteen = {
      44,  135, 156, 147, 170, 73,  112, 85,  171, 95,  186, 74,  74,  165, 143,
      182, 91,  108, 71,  115, 183, 126, 210, 52,  105, 175, 96,  176, 59,  134,
      68,  144, 147, 155, 124, 81,  134, 155, 60,  177, 73,  164, 83,  174, 134,
      184, 89,  110, 162, 111, 88,  127, 102, 193, 112, 194, 84,  211, 89,  137};
  EXPECT_EQ(RgbImageDownsampleCalculatorWithAreaAverage::Run(PatternImage(7, 5), 3)->pixels(),
            seven_by_five);
  EXPECT_EQ(RgbImageDownsampleCalculatorWithAreaAverage::Run(PatternImage(5, 9), 4)->pixels(),
            five_by_nine);
  EXPECT_EQ(RgbImageDownsampleCalculatorWithAreaAverage::Run(PatternImage(11, 13), 5)->pixels(),
            eleven_by_thirteen);
}

TEST(RgbImageDownsampleCalculatorWithAreaAverageTest, SmallImagesAreReturnedAsTheyAre) {
  const std::shared_ptr<domain::frame::RgbImage> image = PatternImage(40, 30);
  EXPECT_EQ(RgbImageDownsampleCalculatorWithAreaAverage::Run(image, 40), image);
  EXPECT_EQ(RgbImageDownsampleCalculatorWithAreaAverage::Run(image, 0), nullptr);
  EXPECT_EQ(RgbImageDownsampleCalculatorWithAreaAverage::Run(nullptr, 10), nullptr);
}

}  // namespace phase::core::geometry
