#include "core/geometry/image/rgb_image_undistortion_calculator_with_bilinear.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "core/geometry/image/image_remap_calculator_with_bilinear.h"
#include "core/geometry/image/rendered_image_byte_converter.h"
#include "core/geometry/image/rendered_image_downsample_calculator_with_area_average.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

struct UndistortionImageSize {
  static constexpr int kWidth_ = 8;
  static constexpr int kHeight_ = 6;
};

static domain::frame::RgbImage MakeGradientImage() {
  domain::frame::RgbImage image;
  image.set_width(UndistortionImageSize::kWidth_);
  image.set_height(UndistortionImageSize::kHeight_);
  std::vector<std::uint8_t>& pixels = image.pixels();
  for (int row = 0; row < UndistortionImageSize::kHeight_; ++row) {
    for (int column = 0; column < UndistortionImageSize::kWidth_; ++column) {
      pixels.push_back(static_cast<std::uint8_t>(column * 30));
      pixels.push_back(static_cast<std::uint8_t>(row * 40));
      pixels.push_back(static_cast<std::uint8_t>(90 + row + column));
    }
  }
  return image;
}

static UndistortionMap MakeShiftedMap(float offset_x, float offset_y) {
  UndistortionMap map;
  map.set_width(UndistortionImageSize::kWidth_);
  map.set_height(UndistortionImageSize::kHeight_);
  for (int row = 0; row < map.height(); ++row) {
    for (int column = 0; column < map.width(); ++column) {
      map.source_x().push_back(static_cast<float>(column) + offset_x);
      map.source_y().push_back(static_cast<float>(row) + offset_y);
    }
  }
  return map;
}

TEST(RgbImageUndistortionCalculatorWithBilinearTest, AnIdentityMapKeepsTheCodes) {
  const domain::frame::RgbImage image = MakeGradientImage();
  const std::shared_ptr<domain::frame::RgbImage> undistorted =
      RgbImageUndistortionCalculatorWithBilinear::Run(image, MakeShiftedMap(0.0f, 0.0f), 0);
  ASSERT_NE(undistorted, nullptr);
  EXPECT_EQ(undistorted->width(), image.width());
  EXPECT_EQ(undistorted->height(), image.height());
  EXPECT_EQ(undistorted->pixels(), image.pixels());
}

TEST(RgbImageUndistortionCalculatorWithBilinearTest, MatchesRemapThenDownsampleThenByteCodes) {
  const domain::frame::RgbImage image = MakeGradientImage();
  const UndistortionMap map = MakeShiftedMap(0.25f, 0.5f);
  for (const auto& max_long_side : {0, 4}) {
    SCOPED_TRACE(max_long_side);
    std::shared_ptr<domain::frame::RenderedImage> expected =
        ImageRemapCalculatorWithBilinear::Run(image, map);
    ASSERT_NE(expected, nullptr);
    if (max_long_side > 0) {
      expected = RenderedImageDownsampleCalculatorWithAreaAverage::Run(*expected, max_long_side);
      ASSERT_NE(expected, nullptr);
    }
    const domain::frame::RgbImage expected_codes = RenderedImageByteConverter::Run(*expected);
    const std::shared_ptr<domain::frame::RgbImage> undistorted =
        RgbImageUndistortionCalculatorWithBilinear::Run(image, map, max_long_side);
    ASSERT_NE(undistorted, nullptr);
    EXPECT_EQ(undistorted->width(), expected_codes.width());
    EXPECT_EQ(undistorted->height(), expected_codes.height());
    EXPECT_EQ(undistorted->pixels(), expected_codes.pixels());
  }
}

TEST(RgbImageUndistortionCalculatorWithBilinearTest, AMapWithoutSamplesGivesNoImage) {
  UndistortionMap empty;
  empty.set_width(UndistortionImageSize::kWidth_);
  empty.set_height(UndistortionImageSize::kHeight_);
  EXPECT_EQ(RgbImageUndistortionCalculatorWithBilinear::Run(MakeGradientImage(), empty, 0),
            nullptr);
  EXPECT_EQ(RgbImageUndistortionCalculatorWithBilinear::Run(domain::frame::RgbImage(),
                                                            MakeShiftedMap(0.0f, 0.0f), 4),
            nullptr);
}

}  // namespace phase::core::geometry
