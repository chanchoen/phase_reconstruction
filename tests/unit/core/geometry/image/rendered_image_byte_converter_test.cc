#include "core/geometry/image/rendered_image_byte_converter.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(RenderedImageByteConverter, RoundsAndClampsEachChannelIntoInterleavedBytes) {
  domain::frame::RenderedImage image;
  image.set_red(Eigen::MatrixXf::Zero(1, 2));
  image.set_green(Eigen::MatrixXf::Zero(1, 2));
  image.set_blue(Eigen::MatrixXf::Zero(1, 2));
  image.red() << 0.5f, -0.2f;
  image.green() << 1.0f, 2.0f;
  image.blue() << 0.1f, 0.0f;
  const domain::frame::RgbImage rgb = RenderedImageByteConverter::Run(image);
  ASSERT_TRUE(rgb.IsValid());
  EXPECT_EQ(rgb.width(), 2);
  EXPECT_EQ(rgb.height(), 1);
  const std::vector<std::uint8_t> expected = {128, 255, 26, 0, 255, 0};
  EXPECT_EQ(rgb.pixels(), expected);
}

}  // namespace phase::core::geometry
