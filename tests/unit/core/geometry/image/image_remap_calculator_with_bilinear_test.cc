#include "core/geometry/image/image_remap_calculator_with_bilinear.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

static domain::frame::RgbImage MakeImage() {
  domain::frame::RgbImage image;
  image.set_width(4);
  image.set_height(3);
  std::vector<std::uint8_t>& pixels = image.pixels();
  for (int row = 0; row < 3; ++row) {
    for (int column = 0; column < 4; ++column) {
      pixels.push_back(static_cast<std::uint8_t>(column * 60));
      pixels.push_back(static_cast<std::uint8_t>(row * 100));
      pixels.push_back(static_cast<std::uint8_t>(17));
    }
  }
  return image;
}

static UndistortionMap MakeMap(int width, int height, float offset_x, float offset_y) {
  UndistortionMap map;
  map.set_width(width);
  map.set_height(height);
  for (int row = 0; row < height; ++row) {
    for (int column = 0; column < width; ++column) {
      map.source_x().push_back(static_cast<float>(column) + offset_x);
      map.source_y().push_back(static_cast<float>(row) + offset_y);
    }
  }
  return map;
}

TEST(ImageRemapCalculatorWithBilinear, IdentityTableReproducesTheCodeValues) {
  const domain::frame::RenderedImage remapped =
      *ImageRemapCalculatorWithBilinear::Run(MakeImage(), MakeMap(4, 3, 0.0f, 0.0f));
  ASSERT_EQ(remapped.red().rows(), 3);
  ASSERT_EQ(remapped.red().cols(), 4);
  EXPECT_EQ(remapped.alpha().size(), 0);
  const Eigen::MatrixXf& red = remapped.red();
  const Eigen::MatrixXf& green = remapped.green();
  const Eigen::MatrixXf& blue = remapped.blue();
  for (int row = 0; row < 3; ++row) {
    for (int column = 0; column < 4; ++column) {
      EXPECT_FLOAT_EQ(red(row, column), column * 60 / 255.0f);
      EXPECT_FLOAT_EQ(green(row, column), row * 100 / 255.0f);
      EXPECT_FLOAT_EQ(blue(row, column), 17 / 255.0f);
    }
  }
}

TEST(ImageRemapCalculatorWithBilinear, InterpolatesLinearlyBetweenPixelCenters) {
  const domain::frame::RenderedImage remapped =
      *ImageRemapCalculatorWithBilinear::Run(MakeImage(), MakeMap(3, 2, 0.25f, 0.5f));
  EXPECT_FLOAT_EQ(remapped.red()(0, 0), 15.0f / 255.0f);
  EXPECT_FLOAT_EQ(remapped.red()(1, 2), 135.0f / 255.0f);
  EXPECT_FLOAT_EQ(remapped.green()(0, 1), 50.0f / 255.0f);
  EXPECT_FLOAT_EQ(remapped.green()(1, 0), 150.0f / 255.0f);
  EXPECT_FLOAT_EQ(remapped.blue()(1, 1), 17.0f / 255.0f);
}

TEST(ImageRemapCalculatorWithBilinear, PositionsOutsideTheImageReadTheNearestEdge) {
  UndistortionMap map = MakeMap(1, 1, 0.0f, 0.0f);
  map.source_x()[0] = -0.5f;
  map.source_y()[0] = 7.0f;
  const domain::frame::RenderedImage remapped =
      *ImageRemapCalculatorWithBilinear::Run(MakeImage(), map);
  EXPECT_FLOAT_EQ(remapped.red()(0, 0), 0.0f);
  EXPECT_FLOAT_EQ(remapped.green()(0, 0), 200.0f / 255.0f);
}

TEST(ImageRemapCalculatorWithBilinear, RejectsAMismatchedTable) {
  UndistortionMap map = MakeMap(2, 2, 0.0f, 0.0f);
  map.source_x().pop_back();
  EXPECT_EQ(ImageRemapCalculatorWithBilinear::Run(MakeImage(), map), nullptr);
  EXPECT_EQ(
      ImageRemapCalculatorWithBilinear::Run(domain::frame::RgbImage(), MakeMap(1, 1, 0.0f, 0.0f)),
      nullptr);
}

}  // namespace phase::core::geometry
